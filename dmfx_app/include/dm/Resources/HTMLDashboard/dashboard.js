const filter = document.getElementById('filter');
const tables = [...document.querySelectorAll('table')];
const details = [...document.querySelectorAll('details')];
let disclosureState = null;

function applyFilter() {
  const pattern = filter.value.toLowerCase();
  if (pattern && disclosureState === null) {
    disclosureState = new Map(details.map(detail => [detail, detail.open]));
  }
  for (const table of tables) {
    let visible = 0;
    for (const row of table.tBodies[0].rows) {
      row.hidden = !row.textContent.toLowerCase().includes(pattern);
      if (!row.hidden) visible++;
    }
    const section = table.closest('.table-section');
    const count = section && section.querySelector('.row-count');
    if (count) count.textContent = `${visible} / ${table.tBodies[0].rows.length} rows`;
  }
  for (const detail of [...details].reverse()) {
    const match = detail.querySelector('summary').textContent.toLowerCase().includes(pattern);
    const contents = detail.querySelector('pre');
    const contentMatch = contents && contents.textContent.toLowerCase().includes(pattern);
    const descendant = [...detail.querySelectorAll('tbody tr')].some(row => !row.hidden);
    const childMatch = [...detail.querySelectorAll('details')].some(child => !child.hidden);
    detail.hidden = pattern !== '' && !match && !contentMatch && !descendant && !childMatch;
    if (pattern && !detail.hidden) detail.open = true;
    if (!pattern && disclosureState !== null) detail.open = disclosureState.get(detail);
  }
  if (!pattern) disclosureState = null;
}
filter.value = new URLSearchParams(location.search).get('q') || '';
filter.addEventListener('input', applyFilter);
applyFilter();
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
      const rows = [...table.tBodies[0].rows];
      rows.sort((first, second) => {
        const firstText = first.cells[column].textContent;
        const secondText = second.cells[column].textContent;
        const firstNumber = numericValue(first.cells[column]);
        const secondNumber = numericValue(second.cells[column]);
        let comparison;
        if (firstNumber !== null && secondNumber !== null) {
          const firstValue = firstNumber[0] * secondNumber[1];
          const secondValue = secondNumber[0] * firstNumber[1];
          comparison = firstValue < secondValue ? -1 : firstValue > secondValue ? 1 : 0;
        } else {
          comparison = firstText.localeCompare(secondText, undefined, {numeric:true});
        }
        return ascending ? comparison : -comparison;
      });
      for (const header of table.tHead.rows[0].cells) header.removeAttribute('aria-sort');
      heading.setAttribute('aria-sort', ascending ? 'ascending' : 'descending');
      for (const row of rows) table.tBodies[0].append(row);
    });
  }
}
