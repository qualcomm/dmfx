// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

const filter = document.getElementById('filter');
const tables = [...document.querySelectorAll('table')];
const details = [...document.querySelectorAll('details')];
const tableStates = tables.map(table => ({
  rows: [...table.tBodies[0].rows].map(row => ({
    row, text: row.textContent.toLowerCase(),
    paths: JSON.parse(row.dataset.inputPaths || '[]')
  })),
  drilldown: table.closest('[data-input-drilldown]') !== null,
  emptySection: table.closest('[data-hide-empty]'),
  count: table.closest('.table-section')?.querySelector('.row-count')
}));
const detailStates = [...details].reverse().map(detail => ({
  detail,
  summary: detail.querySelector('summary'),
  contents: detail.querySelector('pre'),
  rows: [...detail.querySelectorAll('tbody tr')],
  children: [...detail.querySelectorAll('details')]
}));
const collator = new Intl.Collator(undefined, {numeric: true});
let disclosureState = null;
const inputTrees = [];
let selectedInputPath = null;

function matchesSelectedInput(paths) {
  return selectedInputPath === null || paths.some(path =>
    path === selectedInputPath || path.startsWith(`${selectedInputPath}/`));
}

function selectInput(path) {
  selectedInputPath = path;
  applyFilter();
  const target = document.getElementById('input-drilldown');
  if (path !== null) {
    target.focus({preventScroll: true});
    target.scrollIntoView({block: 'start'});
  }
}

function applyFilter() {
  const pattern = filter.value.toLowerCase();
  if (pattern && disclosureState === null) {
    disclosureState = new Map(details.map(detail => [detail, detail.open]));
  }
  let drilldownRows = 0;
  for (const {rows, count, drilldown, emptySection} of tableStates) {
    let visible = 0;
    for (const {row, text, paths} of rows) {
      row.hidden = !text.includes(pattern) || !matchesSelectedInput(paths);
      if (!row.hidden) visible++;
    }
    if (count) count.textContent = `${visible} / ${rows.length} rows`;
    if (emptySection) emptySection.hidden = visible === 0;
    if (drilldown) drilldownRows += visible;
  }
  const drilldownStatus = document.getElementById('input-drilldown-status');
  if (drilldownStatus) {
    drilldownStatus.textContent = selectedInputPath === null
      ? 'Select an input above to inspect its sections and symbols.'
      : `${selectedInputPath}: ${drilldownRows} matching section and symbol rows.`;
    document.getElementById('clear-input-selection').hidden = selectedInputPath === null;
  }
  for (const {detail, summary, contents, rows, children} of detailStates) {
    const match = summary.textContent.toLowerCase().includes(pattern);
    const contentMatch = contents && contents.textContent.toLowerCase().includes(pattern);
    const descendant = rows.some(row => !row.hidden);
    const childMatch = children.some(child => !child.hidden);
    detail.hidden = pattern !== '' && !match && !contentMatch && !descendant && !childMatch;
    if (pattern && !detail.hidden) detail.open = true;
    if (!pattern && disclosureState !== null) detail.open = disclosureState.get(detail);
  }
  if (!pattern) disclosureState = null;
  for (const tree of inputTrees) {
    if (pattern) {
      if (tree.opened === null) {
        tree.opened = tree.instance.get_json('#', {flat: true})
          .filter(node => node.state.opened).map(node => node.id);
      }
      tree.instance.show_all();
      tree.instance.search(pattern);
    } else if (tree.opened !== null) {
      tree.instance.clear_search();
      tree.instance.show_all();
      tree.instance.close_all();
      tree.instance.open_node(tree.opened, false, 0);
      tree.opened = null;
    }
  }
}
filter.value = new URLSearchParams(location.search).get('q') || '';
filter.addEventListener('input', applyFilter);
applyFilter();
const clearInputSelection = document.getElementById('clear-input-selection');
if (clearInputSelection) clearInputSelection.addEventListener('click', () => {
  for (const tree of inputTrees) tree.instance.deselect_all();
  selectInput(null);
});
function numericValue(cell) {
  const exactBytes = (cell.getAttribute('title') || '').match(/^([0-9,\s]+) Bytes$/);
  const text = exactBytes ? exactBytes[1] : cell.textContent;
  const normalized = text.trim().replace(/[,\s]/g, '');
  if (/^(0x[0-9a-f]+|[0-9]+)$/i.test(normalized)) return [BigInt(normalized), 1n];
  const decimal = normalized.match(/^([0-9]+)\.([0-9]+)$/);
  if (decimal) return [BigInt(decimal[1] + decimal[2]), 10n ** BigInt(decimal[2].length)];
  return null;
}
for (const table of tables) {
  for (const [column, heading] of [...table.tHead.rows[0].cells].entries()) {
    const button = heading.querySelector('button');
    if (!button) continue;
    button.addEventListener('click', () => {
      const ascending = heading.getAttribute('aria-sort') !== 'ascending';
      const rows = [...table.tBodies[0].rows].map(row => ({
        row,
        text: row.cells[column].textContent,
        number: numericValue(row.cells[column])
      }));
      rows.sort((first, second) => {
        let comparison;
        if (first.number !== null && second.number !== null) {
          const firstValue = first.number[0] * second.number[1];
          const secondValue = second.number[0] * first.number[1];
          comparison = firstValue < secondValue ? -1 : firstValue > secondValue ? 1 : 0;
        } else {
          comparison = collator.compare(first.text, second.text);
        }
        return ascending ? comparison : -comparison;
      });
      for (const header of table.tHead.rows[0].cells) header.removeAttribute('aria-sort');
      heading.setAttribute('aria-sort', ascending ? 'ascending' : 'descending');
      const fragment = document.createDocumentFragment();
      for (const {row} of rows) fragment.append(row);
      table.tBodies[0].append(fragment);
    });
  }
}

function initializeSummaryChart() {
  const canvas = document.getElementById('summary-chart');
  if (!canvas) return;
  const status = document.getElementById('summary-chart-status');
  canvas.hidden = true;
  status.hidden = false;
  const sections = [...document.getElementById('summary-sizes').tBodies[0].rows].map(row => ({
    label: row.cells[0].textContent.trim(),
    bytes: row.cells[1].textContent.trim(),
    share: row.cells[2].textContent.trim(),
    control: row.querySelector('input[type="checkbox"]'),
    color: row.querySelector('.swatch').style.backgroundColor
  }));
  const maximum = Math.max(0, ...sections.map(section => Number(section.bytes)));
  if (!maximum) {
    status.textContent = 'No section sizes to display.';
    return;
  }
  if (typeof Chart === 'undefined') {
    status.textContent = 'Chart unavailable. Section sizes are listed in the table.';
    return;
  }
  let selectedSections = [];
  const chart = new Chart(canvas, {
    type: 'pie',
    data: {
      labels: [],
      datasets: [{
        data: [],
        backgroundColor: [],
        borderWidth: 0
      }]
    },
    options: {
      color: '#000000',
      responsive: true,
      maintainAspectRatio: false,
      animation: false,
      plugins: {
        legend: {display: false},
        tooltip: {
          callbacks: {
            label(context) {
              const section = selectedSections[context.dataIndex];
              return `${section.label}: ${section.bytes} Bytes (${section.share})`;
            }
          }
        }
      }
    }
  });

  function updateSlices() {
    selectedSections = sections.filter(section => section.control.checked);
    const selectedMaximum = Math.max(0, ...selectedSections.map(section => Number(section.bytes)));
    const total = selectedMaximum
      ? selectedSections.reduce((sum, section) => sum + Number(section.bytes) / selectedMaximum, 0)
      : 0;
    for (const section of selectedSections) {
      section.share = total
        ? `${(100 * (Number(section.bytes) / selectedMaximum) / total).toFixed(2)}%`
        : '0.00%';
    }
    chart.data.labels = selectedSections.map(section => section.label);
    chart.data.datasets[0].data = selectedSections.map(section =>
      selectedMaximum ? Number(section.bytes) / selectedMaximum : 0);
    chart.data.datasets[0].backgroundColor = selectedSections.map(section => section.color);
    canvas.hidden = !selectedMaximum;
    status.hidden = Boolean(selectedMaximum);
    if (!selectedMaximum) status.textContent = 'No selected section sizes to display.';
    chart.update();
  }

  for (const section of sections) section.control.addEventListener('change', updateSlices);
  updateSlices();
}

initializeSummaryChart();

function initializeInputTrees() {
  const widgets = [...document.querySelectorAll('.input-tree-widget')];
  if (!widgets.length) return;
  if (typeof jQuery === 'undefined' || !jQuery.fn.jstree) {
    for (const widget of widgets) {
      widget.closest('section').querySelector('.input-tree-status').textContent =
        'Interactive tree unavailable. Input files and sizes are listed below.';
    }
    return;
  }
  if (!jQuery.jstree.plugins.sizeColumn) {
    jQuery.jstree.plugins.sizeColumn = function(options, parent) {
      this.redraw_node = function() {
        const element = parent.redraw_node.apply(this, arguments);
        if (!element) return element;
        const node = this.get_node(element.id);
        const anchor = element.querySelector('.jstree-anchor');
        const name = document.createElement('span');
        name.className = 'input-tree-name';
        name.textContent = node.text;
        name.title = node.text;
        anchor.replaceChildren(name);
        const size = document.createElement('span');
        size.className = 'input-tree-size';
        size.textContent = node.data.bytes;
        size.title = `${node.data.bytes} Bytes`;
        anchor.append(size);
        for (const [index, usage] of node.data.regions.entries()) {
          const region = document.createElement('span');
          region.className = 'input-tree-region';
          region.style.right = `${(node.data.regions.length - index - 1) * 180}px`;
          region.textContent = usage.text;
          region.title = usage.tooltip;
          anchor.append(region);
        }
        anchor.setAttribute('aria-label', [node.text, `${node.data.bytes} Bytes`,
          ...node.data.regions.map(usage => `${usage.name}, ${usage.text}`)].join(', '));
        return element;
      };
    };
  }
  for (const [treeIndex, widget] of widgets.entries()) {
    let nodeIndex = 0;
    function readNode(element) {
      return {
        id: `input-tree-${treeIndex}-${nodeIndex++}`,
        text: element.dataset.name,
        data: {bytes: element.dataset.size, path: element.dataset.path,
               regions: JSON.parse(element.dataset.regionUsage || '[]')},
        children: [...element.querySelectorAll(':scope > ul > li')].map(readNode)
      };
    }
    const nodes = [...widget.querySelectorAll(':scope > ul > li')].map(readNode);
    const section = widget.closest('section');
    const status = section.querySelector('.input-tree-status');
    const controls = section.querySelector('.input-tree-controls');
    if (!nodes.length) {
      status.textContent = 'No input files available.';
      continue;
    }
    const tree = jQuery(widget);
    tree.on('activate_node.jstree', (event, result) => selectInput(result.node.data.path));
    tree.on('search.jstree', (event, result) => {
      if (!result.nodes.length) result.instance.hide_all();
    });
    tree.one('ready.jstree', () => {
      const instance = tree.jstree(true);
      inputTrees.push({instance, opened: null});
      controls.hidden = false;
      status.hidden = true;
      for (const button of controls.querySelectorAll('button')) {
        button.addEventListener('click', () => {
          if (button.dataset.treeAction === 'expand') instance.open_all();
          else instance.close_all();
        });
      }
      applyFilter();
    });
    tree.jstree({
      core: {
        data: nodes,
        force_text: true,
        worker: false,
        animation: 0,
        multiple: false,
        themes: {icons: false, dots: false, url: false}
      },
      plugins: ['search', 'sizeColumn'],
      search: {
        show_only_matches: true,
        show_only_matches_children: true,
        search_callback(pattern, node) {
          return [node.text, node.data.bytes,
            ...node.data.regions.map(usage => `${usage.name} ${usage.bytes} ${usage.text}`)]
            .join(' ').toLowerCase().includes(pattern.toLowerCase());
        }
      }
    });
  }
}

initializeInputTrees();
