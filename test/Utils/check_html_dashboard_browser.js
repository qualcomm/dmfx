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

async function loadPage(filename) {
  await new Promise((resolve, reject) => {
    frame.onload = resolve;
    frame.onerror = reject;
    frame.src = expected.base + filename;
  });
  return frame.contentDocument;
}

async function run() {
  for (const [filename, models] of Object.entries(expected.pages)) {
    const page = await loadPage(filename);
    const tables = [...page.querySelectorAll('table')];
    assert(tables.length === models.length, `${filename}: missing table`);
    assert(page.querySelectorAll('script').length === 1, `${filename}: script injection`);
    const style = frame.contentWindow.getComputedStyle(page.querySelector('nav'));
    assert(style.position === 'fixed' && style.left === '0px', `${filename}: sidebar CSS missing`);
    for (const [tableIndex, table] of tables.entries()) {
      equal([...table.tHead.rows[0].cells].map(cell => cell.textContent), models[tableIndex].headers,
            `${filename}: browser headers differ from source`);
      equal(rowsOf(table), models[tableIndex].rows, `${filename}: browser data differs from source`);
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
      const count = table.closest('.table-section')?.querySelector('.row-count');
      if (count) assert(count.textContent === `${wanted.length} / ${models[tableIndex].rows.length} rows`,
                        `${filename}: visible row count is incorrect`);
    }
    input.value = '';
    input.dispatchEvent(new frame.contentWindow.Event('input'));
    for (const [tableIndex, table] of tables.entries()) {
      equal(rowsOf(table, true), models[tableIndex].rows, `${filename}: reset loses rows`);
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
    if (filename === 'linker-scripts.html') {
      input.value = 'SECTIONS';
      input.dispatchEvent(new frame.contentWindow.Event('input'));
      assert([...page.querySelectorAll('details')].some(detail => !detail.hidden && detail.querySelector('pre')),
             'Linker script content search fails');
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
  result.textContent = 'PASS: all dashboard browser checks';
}

run().catch(error => {
  result.textContent = `FAIL: ${error.stack || error}`;
});
