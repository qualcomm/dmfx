// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

const frame = document.getElementById('page');
const result = document.getElementById('result');
const expected = window.dashboardTests;

function assert(condition, message) {
  if (!condition) throw new Error(message);
}

function rowsOf(table, visibleOnly = false) {
  return [...table.tBodies[0].rows]
    .filter(row => !visibleOnly || !row.hidden)
    .map(row => [...row.cells].map(cell => cell.textContent));
}

function equal(actual, wanted, message) {
  assert(JSON.stringify(actual) === JSON.stringify(wanted), message);
}

function checkEmptyInputTable(table, visibleRows) {
  const section = table.closest('[data-hide-empty]');
  if (section) {
    assert(table.tBodies[0].rows.length > 0, 'Empty input table should be omitted');
    assert(section.hidden === (visibleRows === 0), 'Input table visibility does not match its rows');
  }
}

function checkInputMemoryColumns(page) {
  const regions = expected.pages['memory-reports.html'][0].rows;
  for (const section of page.querySelectorAll('[data-hide-empty]')) {
    const table = section.querySelector('table');
    const headers = [...table.tHead.rows[0].cells];
    equal(headers.slice(5).map(cell => cell.textContent), regions.map(row => row[0]),
          'Input memory region columns differ from Memory Reports');
    for (const [regionIndex, region] of regions.entries()) {
      const column = regionIndex + 5;
      const originalRows = [...table.tBodies[0].rows];
      const sizes = originalRows.map(row => BigInt(row.cells[column].title.replace(/ Bytes$/, '').replace(/,/g, '')));
      for (const [rowIndex, row] of originalRows.entries()) {
        const display = row.cells[column].textContent.match(/^([0-9,.]+)(B|KB|MB|GB|TB) \| ([0-9.]+)%$/);
        assert(display, 'Input memory usage format is incorrect');
        const percentage = Number(region[3]) ? 100 * Number(sizes[rowIndex]) / Number(region[3]) : 0;
        assert(Math.abs(Number(display[3]) - percentage) <= Math.max(0.00501, percentage * 1e-14),
               'Input memory percentage is not relative to region capacity');
      }
      const sorted = [...sizes].sort((first, second) => first < second ? -1 : first > second ? 1 : 0);
      headers[column].querySelector('button').click();
      const sortedSizes = [...table.tBodies[0].rows].map(row => row.cells[column].title.replace(/ Bytes$/, '').replace(/,/g, ''));
      equal(sortedSizes, sorted.map(size => size.toString()), 'Input memory usage fails exact numeric sorting');
      for (const row of originalRows) table.tBodies[0].appendChild(row);
    }
  }
}

async function loadPage(filename) {
  await new Promise((resolve, reject) => {
    frame.onload = resolve;
    frame.onerror = reject;
    frame.src = expected.base + filename;
  });
  return frame.contentDocument;
}

async function run() {
  if (expected.memoryOnly) {
    const page = await loadPage('memory-reports.html');
    const models = expected.pages['memory-reports.html'];
    const tables = [...page.querySelectorAll('table')];
    equal(tables.length, models.length, 'Memory report tables are missing');
    assert(page.querySelector('h1').textContent === 'Memory Reports',
           'Memory Reports page title is missing');
    assert(page.querySelector('nav [aria-current="page"]').getAttribute('href') ===
           'memory-reports.html', 'Memory Reports navigation is not selected');
    for (const [index, table] of tables.entries()) {
      equal([...table.tHead.rows[0].cells].map(cell => cell.textContent),
            models[index].headers, 'Memory report headers differ');
      equal(rowsOf(table), models[index].rows, 'Memory report data differs');
      const sizeColumn = models[index].headers.indexOf('Size (Bytes)');
      if (sizeColumn !== -1 && table.closest('details')) {
        const sizes = rowsOf(table).map(row => BigInt(row[sizeColumn]));
        assert(sizes.every((size, position) => position === 0 || sizes[position - 1] >= size),
               'Memory region output sections must start largest first');
      }
    }
    const summary = tables[0];
    const column = models[0].headers.indexOf('Used (Bytes)');
    const counts = models[0].rows.map(row => row[column]);
    const sorted = [...counts].sort((first, second) => {
      const firstValue = BigInt(first);
      const secondValue = BigInt(second);
      return firstValue < secondValue ? -1 : firstValue > secondValue ? 1 : 0;
    });
    const heading = summary.tHead.rows[0].cells[column].querySelector('button');
    heading.click();
    equal(rowsOf(summary).map(row => row[column]), sorted,
          'Memory usage fails numeric ascending sorting');
    heading.click();
    equal(rowsOf(summary).map(row => row[column]), [...sorted].reverse(),
          'Memory usage fails numeric descending sorting');
    for (const meter of page.querySelectorAll('.memory-usage-bar')) {
      const value = Number(meter.getAttribute('aria-valuenow'));
      assert(value >= 0 && value <= 100, 'Memory usage meter is out of bounds');
      assert(Number.parseFloat(meter.firstElementChild.style.width) === value,
             'Memory usage meter width differs from its value');
    }
    const disclosures = [...page.querySelectorAll('details')];
    if (disclosures.length) {
      const detail = disclosures[0];
      detail.open = false;
      detail.querySelector('summary').click();
      assert(detail.open, 'Memory region disclosure does not open');
    }
    const filter = page.getElementById('filter');
    filter.value = models[0].rows.length ? models[0].rows[0][0] : 'no-region';
    filter.dispatchEvent(new frame.contentWindow.Event('input'));
    for (const table of tables) {
      assert(rowsOf(table, true).every(row =>
        row.join('').toLowerCase().includes(filter.value.toLowerCase())),
        'Memory report filtering leaves nonmatching rows visible');
    }
    filter.value = '';
    filter.dispatchEvent(new frame.contentWindow.Event('input'));
    for (const table of tables)
      assert([...table.tBodies[0].rows].every(row => !row.hidden),
             'Clearing memory report filter loses rows');
    const inputPage = await loadPage('input-analysis.html');
    await checkInputTree(inputPage);
    checkInputMemoryColumns(inputPage);
    checkInputTreeFallback(await loadPage('../input-tree-fallback.html'));
    result.textContent = 'PASS: Memory Reports and input usage browser checks';
    return;
  }
  for (const [filename, models] of Object.entries(expected.pages)) {
    const page = await loadPage(filename);
    const tables = [...page.querySelectorAll('table')];
    assert(tables.length === models.length, `${filename}: missing table`);
    const scriptNames = [...page.querySelectorAll('script')].map(script => script.getAttribute('src'));
    const expectedScripts = filename === 'index.html' ? [expected.cdn.chart, 'dashboard.js'] :
      filename === 'input-analysis.html' ? [expected.cdn.jquery, expected.cdn.jstree, 'dashboard.js'] : ['dashboard.js'];
    equal(scriptNames, expectedScripts,
          `${filename}: unexpected scripts`);
    const style = frame.contentWindow.getComputedStyle(page.querySelector('nav'));
    assert(style.position === 'fixed' && style.left === '0px', `${filename}: sidebar CSS missing`);
    for (const [tableIndex, table] of tables.entries()) {
      const cells = [...table.querySelectorAll('th, td')];
      for (const cell of cells) {
        const style = frame.contentWindow.getComputedStyle(cell);
        for (const side of ['Top', 'Right', 'Bottom', 'Left']) {
          assert(style[`border${side}Style`] === 'solid' && style[`border${side}Width`] === '1px',
                 `${filename}: missing table gridline`);
        }
      }
      equal([...table.tHead.rows[0].cells].map(cell => cell.textContent), models[tableIndex].headers,
            `${filename}: browser headers differ from source`);
      equal(rowsOf(table), models[tableIndex].rows, `${filename}: browser data differs from source`);
    }
    if (filename === 'index.html') {
      const canvas = page.getElementById('summary-chart');
      const status = page.getElementById('summary-chart-status');
      const Chart = frame.contentWindow.Chart;
      assert(typeof Chart === 'function', 'Chart.js did not load from CDN');
      assert(models[0].rows.some(row => row[0] === 'Ignore'),
             'Summary table must include Ignore');
      const controls = [...page.querySelectorAll('.summary-slice-control input')];
      equal(controls.map(control => control.closest('label').textContent.trim()),
            models[0].rows.map(row => row[0]), 'Slice controls differ from summary types');
      for (const control of controls) {
        const label = control.closest('label').textContent.trim();
        assert(control.checked === (label !== 'Debug'), `Incorrect default selection for ${label}`);
        assert(control.getAttribute('aria-label') === `Show ${label} slice`,
               'Slice control lacks an accessible label');
      }
      const sections = models[0].rows.filter(row => row[0] !== 'Debug').map(row => [...row]);
      const colors = {
        Code: '#75FA61', Data: '#3282F6', BSS: '#EE8AF8',
        'Read Only': '#FFFD55', 'No Alloc': '#FF6E81', Debug: '#808080',
        Ignore: '#90a4ae'
      };
      for (const row of tables[0].tBodies[0].rows) {
        const label = row.cells[0].textContent.trim();
        if (colors[label]) {
          const swatch = row.querySelector('.swatch');
          const expectedSwatch = page.createElement('span');
          expectedSwatch.style.backgroundColor = colors[label];
          assert(swatch.style.backgroundColor === expectedSwatch.style.backgroundColor,
                 `Incorrect summary color for ${label}`);
        }
      }
      const maximum = Math.max(0, ...sections.map(row => Number(row[1])));
      const chart = Chart.getChart(canvas);
      assert(canvas.getAttribute('aria-describedby') === 'summary-sizes', 'Chart lacks accessible data table');
      if (maximum) {
        assert(chart && chart.config.type === 'pie', 'Summary pie chart was not initialized');
        assert(chart.options.color === '#000000',
               'Summary pie labels are not configured black');
        assert(!canvas.hidden && status.hidden, 'Chart visibility is incorrect');
        equal([...chart.data.labels], sections.map(row => row[0]), 'Chart labels differ from summary');
        equal([...chart.data.datasets[0].data], sections.map(row => Number(row[1]) / maximum),
              'Chart proportions differ from summary');
        const arcs = chart.getDatasetMeta(0).data;
        const total = sections.reduce((sum, row) => sum + Number(row[1]) / maximum, 0);
        for (const [index, section] of sections.entries()) {
          section[2] = `${(100 * (Number(section[1]) / maximum) / total).toFixed(2)}%`;
          const expectedColor = page.createElement('span');
          expectedColor.style.backgroundColor = colors[section[0]];
          assert(chart.data.datasets[0].backgroundColor[index] === expectedColor.style.backgroundColor,
                 `Incorrect pie color for ${section[0]}`);
          assert(Math.abs(arcs[index].circumference - 2 * Math.PI * Number(section[1]) / maximum / total) < 1e-10,
                 'Pie slice angle differs from summary');
          const tooltip = chart.options.plugins.tooltip.callbacks.label({dataIndex: index});
          assert(tooltip === `${section[0]}: ${section[1]} Bytes (${section[2]})`,
                 'Chart tooltip loses exact byte totals or percentages');
        }
        assert(canvas.width > 0 && canvas.height > 0, 'Chart canvas has no dimensions');
        const pixels = canvas.getContext('2d').getImageData(0, 0, canvas.width, canvas.height).data;
        assert(pixels.some((value, index) => index % 4 === 3 && value > 0), 'Pie chart rendered no pixels');
        const hoveredIndex = sections.findIndex(section => Number(section[1]) > 0);
        const point = arcs[hoveredIndex].getCenterPoint();
        const bounds = canvas.getBoundingClientRect();
        canvas.dispatchEvent(new frame.contentWindow.MouseEvent('mousemove', {
          clientX: bounds.left + point.x,
          clientY: bounds.top + point.y,
          bubbles: true
        }));
        await new Promise(resolve => setTimeout(resolve, 50));
        assert(chart.tooltip.getActiveElements().some(element => element.index === hoveredIndex),
               'Hovering a pie slice does not activate its tooltip');
        const hoveredSection = sections[hoveredIndex];
        assert(chart.tooltip.body[0].lines[0] ===
               `${hoveredSection[0]}: ${hoveredSection[1]} Bytes (${hoveredSection[2]})`,
               'Rendered hover tooltip loses exact values');
        frame.width = '360';
        frame.getBoundingClientRect();
        await new Promise(resolve => setTimeout(resolve, 50));
        assert(canvas.getBoundingClientRect().width <= canvas.parentElement.getBoundingClientRect().width,
               'Chart overflows its responsive container');
        frame.width = '1200';
        const debug = controls.find(control => control.closest('label').textContent.trim() === 'Debug');
        if (debug) {
          debug.click();
          equal([...chart.data.labels], models[0].rows.map(row => row[0]),
                'Checking Debug does not restore its slice');
          const debugIndex = chart.data.labels.indexOf('Debug');
          assert(chart.options.plugins.tooltip.callbacks.label({dataIndex: debugIndex}).startsWith('Debug:'),
                 'Debug tooltip refers to the wrong section');
          debug.click();
          equal([...chart.data.labels], sections.map(row => row[0]),
                'Unchecking Debug does not remove its slice');
        }
        for (const control of controls) if (control.checked) control.click();
        equal([...chart.data.labels], [], 'Unchecked slices remain in chart');
        assert(canvas.hidden && !status.hidden &&
               status.textContent === 'No selected section sizes to display.',
               'All-unchecked chart lacks an empty selection message');
        const selected = controls.find(control => {
          const label = control.closest('label').textContent.trim();
          return models[0].rows.some(row => row[0] === label && Number(row[1]) > 0);
        });
        selected.click();
        const selectedLabel = selected.closest('label').textContent.trim();
        equal([...chart.data.labels], [selectedLabel], 'Single selected slice is incorrect');
        assert(!canvas.hidden && status.hidden, 'Rechecking a slice does not restore the chart');
        assert(Math.abs(chart.getDatasetMeta(0).data[0].circumference - 2 * Math.PI) < 1e-10,
               'Selected slice does not use the full pie');
        assert(chart.options.plugins.tooltip.callbacks.label({dataIndex: 0}).endsWith('(100.00%)'),
               'Tooltip share is not recalculated for selected slices');
        for (const control of controls) {
          const wanted = control.closest('label').textContent.trim() !== 'Debug';
          if (control.checked !== wanted) control.click();
        }
        equal([...chart.data.labels], sections.map(row => row[0]), 'Restoring selection loses slices');
        equal(rowsOf(tables[0]), models[0].rows, 'Slice selection changes summary table values');
      } else {
        assert(!chart && canvas.hidden && !status.hidden, 'Empty summary should not create a chart');
        assert(status.textContent === 'No section sizes to display.', 'Empty chart message missing');
      }
    }
    const input = page.getElementById('filter');
    const disclosures = [...page.querySelectorAll('details')];
    for (const [detailIndex, detail] of disclosures.entries()) detail.open = detailIndex % 2 === 0;
    const originalDisclosureState = disclosures.map(detail => detail.open);
    input.value = 'object_global';
    input.dispatchEvent(new frame.contentWindow.Event('input'));
    for (const [tableIndex, table] of tables.entries()) {
      const wanted = models[tableIndex].rows.filter(row => row.join('').toLowerCase().includes('object_global'));
      equal(rowsOf(table, true), wanted, `${filename}: row filtering is incorrect`);
      checkEmptyInputTable(table, wanted.length);
      const count = table.closest('.table-section')?.querySelector('.row-count');
      if (count) assert(count.textContent === `${wanted.length} / ${models[tableIndex].rows.length} rows`,
                        `${filename}: visible row count is incorrect`);
    }
    input.value = '';
    input.dispatchEvent(new frame.contentWindow.Event('input'));
    for (const [tableIndex, table] of tables.entries()) {
      equal(rowsOf(table, true), models[tableIndex].rows, `${filename}: reset loses rows`);
      checkEmptyInputTable(table, models[tableIndex].rows.length);
    }
    if (filename === 'index.html') {
      const canvas = page.getElementById('summary-chart');
      const chart = frame.contentWindow.Chart.getChart(canvas);
      if (chart) {
        equal([...chart.data.labels], models[0].rows.filter(row => row[0] !== 'Debug').map(row => row[0]),
              'Filtering must not change summary chart data');
        chart.destroy();
        frame.contentWindow.Chart = undefined;
        frame.contentWindow.initializeSummaryChart();
        const status = page.getElementById('summary-chart-status');
        assert(canvas.hidden && !status.hidden && status.textContent.startsWith('Chart unavailable.'),
               'Missing Chart.js should leave an accessible fallback');
        equal(rowsOf(tables[0]), models[0].rows, 'Missing chart library loses summary data');
      }
    }
    assert([...page.querySelectorAll('details')].every(detail => !detail.hidden), `${filename}: reset hides drilldowns`);
    equal(disclosures.map(detail => detail.open), originalDisclosureState,
          `${filename}: reset loses disclosure state`);
    if (filename === 'output-sections.html') {
      const table = tables[0];
      for (const [column, sortedRows] of Object.entries(expected.sorts)) {
        const heading = table.tHead.rows[0].cells[Number(column)];
        const button = heading.querySelector('button');
        button.click();
        equal(rowsOf(table), sortedRows, `Numeric ascending sort fails for ${column}`);
        assert(heading.getAttribute('aria-sort') === 'ascending', 'Ascending state missing');
        button.click();
        const descending = [...rowsOf(table)].map(row => row[Number(column)]);
        equal(descending, [...sortedRows].reverse().map(row => row[Number(column)]),
              `Numeric descending sort fails for ${column}`);
        assert(heading.getAttribute('aria-sort') === 'descending', 'Descending state missing');
      }
    }
    if (filename === 'rules.html') {
      const column = models[0].headers.indexOf('Matched Sections');
      assert(column >= 0, 'Rules table lacks matched-section counts');
      const counts = models[0].rows.map(row => row[column]);
      const sortedCounts = [...counts].sort((first, second) => {
        const firstCount = BigInt(first.replaceAll(',', ''));
        const secondCount = BigInt(second.replaceAll(',', ''));
        return firstCount < secondCount ? -1 : firstCount > secondCount ? 1 : 0;
      });
      const button = tables[0].tHead.rows[0].cells[column].querySelector('button');
      button.click();
      equal(rowsOf(tables[0]).map(row => row[column]), sortedCounts,
            'Matched-section counts fail numeric ascending sorting');
      button.click();
      equal(rowsOf(tables[0]).map(row => row[column]), [...sortedCounts].reverse(),
            'Matched-section counts fail numeric descending sorting');
    }
    if (filename === 'rules.html' && disclosures.length) {
      const details = [...page.querySelectorAll('details')];
      assert(details.length >= 2, 'Fixture must cover a rule and nested input sections');
      const detail = details[0];
      detail.open = false;
      detail.querySelector('summary').click();
      assert(detail.open && detail.querySelector('table'), 'Rule drilldown cannot be expanded');
      const nested = detail.querySelector('details');
      const summary = nested.querySelector('summary');
      const originalSummary = summary.textContent;
      summary.textContent = 'nested-only-needle';
      detail.open = false;
      nested.open = false;
      input.value = 'nested-only-needle';
      input.dispatchEvent(new frame.contentWindow.Event('input'));
      assert(!nested.hidden && !detail.hidden && nested.open && detail.open,
             'Nested summary search hides its parent rule');
      input.value = '';
      input.dispatchEvent(new frame.contentWindow.Event('input'));
      assert(!nested.open && !detail.open, 'Nested summary search loses collapsed state');
      summary.textContent = originalSummary;
    }
    if (filename === 'linker-scripts.html' && disclosures.length) {
      input.value = 'SECTIONS';
      input.dispatchEvent(new frame.contentWindow.Event('input'));
      assert([...page.querySelectorAll('details')].some(detail => !detail.hidden && detail.querySelector('pre')),
             'Linker script content search fails');
    }
    if (filename === 'input-analysis.html') {
      await checkInputTree(page);
      checkInputMemoryColumns(page);
    }
  }
  const queried = await loadPage('search.html?q=object_global');
  assert(queried.getElementById('filter').value === 'object_global', 'URL search query ignored');
  assert([...queried.querySelectorAll('tbody tr')].filter(row => !row.hidden).every(row => row.textContent.includes('object_global')),
         'URL search query does not filter rows');
  frame.width = '600';
  frame.getBoundingClientRect();
  await new Promise(resolve => setTimeout(resolve, 50));
  assert(frame.contentWindow.getComputedStyle(queried.querySelector('nav')).position === 'static', 'Mobile navigation overlaps content');
  assert(frame.contentWindow.getComputedStyle(queried.querySelector('main')).marginLeft === '0px', 'Mobile content retains sidebar gap');
  const fallback = await loadPage('../input-tree-fallback.html');
  checkInputTreeFallback(fallback);
  result.textContent = 'PASS: all dashboard browser checks';
}

function checkInputTreeFallback(fallback) {
  const widget = fallback.querySelector('.input-tree-widget');
  assert(!fallback.defaultView.jQuery.fn.jstree, 'Fallback fixture unexpectedly loads jsTree');
  assert(widget.querySelectorAll('.input-tree-size').length === flattenTree(expected.tree).length,
         'Missing jsTree loses readable input sizes');
  equal([...widget.querySelectorAll('.input-tree-region')].map(cell => [cell.textContent, cell.title]),
        flattenTree(expected.tree).flatMap(node => node.regions.map(usage => [usage.text, usage.tooltip])),
        'Missing jsTree loses memory region columns');
  assert(widget.closest('section').querySelector('.input-tree-controls').hidden,
         'Missing jsTree exposes nonfunctional controls');
  assert(widget.closest('section').querySelector('.input-tree-status').textContent.startsWith('Interactive tree unavailable.'),
         'Missing jsTree fallback message is unavailable');
}

function flattenTree(nodes) {
  return nodes.flatMap(node => [node, ...flattenTree(node.children)]);
}

async function checkInputTree(page) {
  const titles = [...page.querySelectorAll('[data-input-drilldown] h2')].map(title => title.textContent);
  equal(titles, ['Symbols', 'Input Sections', 'Output Sections'], 'Input drilldown table order is incorrect');
  for (const table of page.querySelectorAll('table')) {
    checkEmptyInputTable(table, rowsOf(table, true).length);
  }
  const jquery = frame.contentWindow.jQuery;
  assert(jquery && jquery.fn.jstree, 'jQuery/jsTree did not load from CDN');
  const widget = page.querySelector('.input-tree-widget');
  const section = widget.closest('section');
  const status = section.querySelector('.input-tree-status');
  const controls = section.querySelector('.input-tree-controls');
  const headers = [...section.querySelectorAll('.input-tree-columns span')];
  equal(headers.map(header => header.textContent), ['Input Files', 'Size (Bytes)',
    ...expected.pages['memory-reports.html'][0].rows.map(row => `${row[0]} Usage`)],
    'Tree memory region columns must follow Size');
  if (!expected.tree.length) {
    assert(!jquery(widget).jstree(true) && controls.hidden, 'Empty tree should not create controls');
    assert(status.textContent === 'No input files available.', 'Empty tree message missing');
    return;
  }
  await new Promise(resolve => {
    if (!controls.hidden) resolve();
    else jquery(widget).one('ready.jstree', resolve);
  });
  const tree = jquery(widget).jstree(true);
  assert(tree && !controls.hidden && status.hidden, 'Input tree did not initialize');
  function snapshot(nodeID) {
    const node = tree.get_node(nodeID);
    return {text: node.text, bytes: node.data.bytes, path: node.data.path,
            regions: node.data.regions, children: node.children.map(snapshot)};
  }
  equal(tree.get_node('#').children.map(snapshot), expected.tree, 'Input tree data differs from exported hierarchy');
  const branches = tree.get_json('#', {flat: true}).filter(node => tree.get_node(node.id).children.length);
  assert(branches.every(node => !tree.is_open(node.id)), 'Input tree should start collapsed');
  controls.querySelector('[data-tree-action="expand"]').click();
  assert(branches.every(node => tree.is_open(node.id)), 'Expand all leaves branches collapsed');
  for (const node of tree.get_json('#', {flat: true})) {
    const element = tree.get_node(node.id, true)[0];
    const name = element.querySelector('.input-tree-name');
    const size = element.querySelector('.input-tree-size');
    assert(name.textContent === node.text, 'Input name became HTML or lost characters');
    assert(size.textContent === node.data.bytes && size.title === `${node.data.bytes} Bytes`,
           'Input tree size loses exact bytes');
    assert(size.getBoundingClientRect().width > 0, 'Size column has no visible width');
    const usageColumns = [...element.querySelector('.jstree-anchor').querySelectorAll('.input-tree-region')];
    equal(usageColumns.map(cell => [cell.textContent, cell.title]),
          node.data.regions.map(usage => [usage.text, usage.tooltip]),
          'Interactive tree loses region usage');
    for (const [index, cell] of [size, ...usageColumns].entries()) {
      assert(Math.abs(cell.getBoundingClientRect().right - headers[index + 1].getBoundingClientRect().right) < 1,
             'Tree usage columns do not align with their headers');
      assert(cell.getBoundingClientRect().width > 0, 'Tree usage column has no visible width');
    }
    assert(node.data.regions.every(usage => element.querySelector('.jstree-anchor')
      .getAttribute('aria-label').includes(`${usage.name}, ${usage.text}`)),
      'Tree accessibility label loses region usage');
    const style = frame.contentWindow.getComputedStyle(size);
    assert(style.borderLeftStyle === 'solid' && style.borderLeftWidth === '1px',
           'Tree size column lacks a gridline');
    const rowStyle = frame.contentWindow.getComputedStyle(element.querySelector('.jstree-anchor'));
    assert(rowStyle.borderBottomStyle === 'solid' && rowStyle.borderBottomWidth === '1px',
           'Tree row gridline is missing');
  }
  assert(frame.contentWindow.getComputedStyle(widget).backgroundImage.includes('repeating-linear-gradient'),
         'Tree rows lack horizontal gridlines');
  const positions = [...widget.querySelectorAll('.input-tree-size')].map(size => size.getBoundingClientRect().right);
  assert(positions.every(position => Math.abs(position - positions[0]) < 1), 'Tree size column is not aligned');
  if (branches.length) {
    const root = branches[0];
    const element = tree.get_node(root.id, true)[0];
    element.querySelector('.jstree-ocl').click();
    assert(!tree.is_open(root.id), 'Branch toggle does not collapse');
    element.querySelector('.jstree-ocl').click();
    assert(tree.is_open(root.id), 'Branch toggle does not expand');
    const anchor = element.querySelector('.jstree-anchor');
    anchor.focus();
    anchor.dispatchEvent(new frame.contentWindow.KeyboardEvent('keydown', {
      key: 'ArrowLeft', keyCode: 37, which: 37, bubbles: true
    }));
    assert(!tree.is_open(root.id), 'Keyboard collapse is unavailable');
    anchor.dispatchEvent(new frame.contentWindow.KeyboardEvent('keydown', {
      key: 'ArrowRight', keyCode: 39, which: 39, bubbles: true
    }));
    assert(tree.is_open(root.id), 'Keyboard expand is unavailable');
  }
  controls.querySelector('[data-tree-action="collapse"]').click();
  assert(branches.every(node => !tree.is_open(node.id)), 'Collapse all leaves branches expanded');
  const input = page.getElementById('filter');
  const leaf = tree.get_json('#', {flat: true}).find(node => !tree.get_node(node.id).children.length);
  input.value = leaf.text;
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  assert(!tree.is_hidden(leaf.id), 'Search hides matching input');
  assert(tree.get_node(leaf.id).parents.filter(parent => parent !== '#').every(parent => tree.is_open(parent)),
         'Search does not expand matching ancestors');
  input.value = 'no-such-input-file-needle';
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  assert(tree.get_json('#', {flat: true}).every(node => tree.is_hidden(node.id)), 'Unmatched tree nodes remain visible');
  input.value = '';
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  assert(branches.every(node => !tree.is_open(node.id)), 'Clearing tree search loses collapsed state');
  assert(tree.get_json('#', {flat: true}).every(node => !tree.is_hidden(node.id)), 'Clearing tree search loses nodes');
  input.value = leaf.data.bytes;
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  assert(!tree.is_hidden(leaf.id), 'Tree size search fails');
  if (leaf.data.regions.length) {
    input.value = leaf.data.regions[0].text;
    input.dispatchEvent(new frame.contentWindow.Event('input'));
    assert(!tree.is_hidden(leaf.id), 'Tree memory usage search fails');
  }
  input.value = '';
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  controls.querySelector('[data-tree-action="expand"]').click();
  input.value = leaf.text;
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  input.value = '';
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  assert(branches.every(node => tree.is_open(node.id)), 'Clearing tree search loses expanded state');
  function checkDrilldown(node) {
    tree.deselect_all();
    tree.get_node(node.id, true)[0].querySelector('.jstree-anchor').click();
    const target = page.getElementById('input-drilldown');
    assert(page.activeElement === target, 'Input activation does not focus its drilldown');
    assert(Math.abs(target.getBoundingClientRect().top - 20) < 2,
           'Input activation does not scroll to its drilldown below');
    assert(page.getElementById('input-drilldown-status').textContent.startsWith(`${node.data.path}:`),
           'Selected input path is not identified');
    assert(!page.getElementById('clear-input-selection').hidden, 'Selection reset control is missing');
    const tables = [...page.querySelectorAll('table')];
    for (const [index, table] of tables.entries()) {
      const model = expected.pages['input-analysis.html'][index];
      const wanted = model.rows.filter((row, rowIndex) => model.paths[rowIndex].some(path =>
        path === node.data.path || path.startsWith(`${node.data.path}/`)));
      equal(rowsOf(table, true), wanted, 'Input click shows details from a different input');
      checkEmptyInputTable(table, wanted.length);
    }
  }
  checkDrilldown(leaf);
  input.value = 'object_global';
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  const tables = [...page.querySelectorAll('table')];
  for (const [index, table] of tables.entries()) {
    const model = expected.pages['input-analysis.html'][index];
    const wanted = model.rows.filter((row, rowIndex) => row.join('').toLowerCase().includes('object_global') &&
      model.paths[rowIndex].some(path => path === leaf.data.path || path.startsWith(`${leaf.data.path}/`)));
    equal(rowsOf(table, true), wanted, 'Text filtering ignores the selected input');
    checkEmptyInputTable(table, wanted.length);
  }
  input.value = '';
  input.dispatchEvent(new frame.contentWindow.Event('input'));
  if (branches.length) checkDrilldown(tree.get_node(branches[0].id));
  page.getElementById('clear-input-selection').click();
  for (const [index, table] of tables.entries()) {
    equal(rowsOf(table, true), expected.pages['input-analysis.html'][index].rows,
          'Show all inputs loses rows');
    checkEmptyInputTable(table, expected.pages['input-analysis.html'][index].rows.length);
  }
  assert(page.getElementById('clear-input-selection').hidden, 'Selection reset remains active');
  tree.deselect_all();
  const anchor = tree.get_node(leaf.id, true)[0].querySelector('.jstree-anchor');
  anchor.focus();
  anchor.dispatchEvent(new frame.contentWindow.KeyboardEvent('keydown', {
    key: 'Enter', keyCode: 13, which: 13, bubbles: true
  }));
  assert(page.activeElement === page.getElementById('input-drilldown'),
         'Keyboard input activation does not navigate to details');
  page.getElementById('clear-input-selection').click();
}

run().catch(error => {
  result.textContent = `FAIL: ${error.stack || error}`;
});
