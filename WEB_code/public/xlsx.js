import { EVENT_LABELS, formatTime } from './model.js';

const encoder = new TextEncoder();
function xml(value) {
  return String(value ?? '').replace(/[\u0000-\u0008\u000B\u000C\u000E-\u001F\uFFFE\uFFFF]/g, '')
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;').replace(/'/g, '&apos;');
}
function crc32(data) {
  let c = 0xFFFFFFFF;
  for (const b of data) {
    c ^= b;
    for (let k = 0; k < 8; k++) c = c & 1 ? (c >>> 1) ^ 0xEDB88320 : c >>> 1;
  }
  return (c ^ 0xFFFFFFFF) >>> 0;
}
function bytes(size, fields) {
  const value = new Uint8Array(size), view = new DataView(value.buffer);
  for (const [offset, width, n] of fields) width === 4 ? view.setUint32(offset, n, true) : view.setUint16(offset, n, true);
  return value;
}
function concat(parts) {
  const result = new Uint8Array(parts.reduce((n, p) => n + p.length, 0));
  let position = 0;
  for (const p of parts) { result.set(p, position); position += p.length; }
  return result;
}
// Uncompressed ZIP/OOXML: no CDN, executable formula, or third-party spreadsheet dependency.
export function zipFiles(files) {
  const local = [], central = [];
  let offset = 0;
  for (const [name, content] of Object.entries(files)) {
    const filename = encoder.encode(name), data = encoder.encode(content), crc = crc32(data);
    const h = bytes(30, [[0,4,0x04034B50],[4,2,20],[6,2,0x0800],[12,2,0x21],[14,4,crc],[18,4,data.length],[22,4,data.length],[26,2,filename.length]]);
    const c = bytes(46, [[0,4,0x02014B50],[4,2,20],[6,2,20],[8,2,0x0800],[14,2,0x21],[16,4,crc],[20,4,data.length],[24,4,data.length],[28,2,filename.length],[42,4,offset]]);
    local.push(h, filename, data); central.push(c, filename);
    offset += h.length + filename.length + data.length;
  }
  const directory = concat(central), count = Object.keys(files).length;
  const end = bytes(22, [[0,4,0x06054B50],[8,2,count],[10,2,count],[12,4,directory.length],[16,4,offset]]);
  return concat([...local, directory, end]);
}

export function createWorkbook(events, { from, to, mode = 'live' }) {
  const rows = [
    ['BÁO CÁO TRUY CẬP — MỘT CỬA'],
    [`Từ ${from} đến ${to} · Giờ Việt Nam (UTC+7) · ${mode === 'demo' ? 'DỮ LIỆU MÔ PHỎNG' : 'DỮ LIỆU FIREBASE'}`],
    ['Chỉ phản ánh lượt ghi nhận; không suy ra số người đang ở trong cửa.'],
    ['Thời gian (VN)', 'UID', 'Tên người dùng', 'Sự kiện', 'Mở đầu ra lúc (VN)', 'Chiều', 'Lý do', 'Mã sự kiện'],
    ...events.map(e => [formatTime(e.timestamp, true), e.uid || '—', e.name || '—', EVENT_LABELS[e.type], e.openedAt ? formatTime(e.openedAt, true) : 'Chưa ghi nhận',
      e.direction === 'in' ? 'Vào' : e.direction === 'out' ? 'Ra' : 'Chưa xác định', e.reason || '—', e.id])
  ];
  const content = rows.map((r, i) => `<row r="${i + 1}">${r.map((v, j) => `<c r="${String.fromCharCode(65 + j)}${i + 1}" t="inlineStr"${i < 4 ? ' s="1"' : ''}><is><t xml:space="preserve">${xml(v)}</t></is></c>`).join('')}</row>`).join('');
  return zipFiles({
    '[Content_Types].xml': '<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/><Override PartName="/xl/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml"/></Types>',
    '_rels/.rels': '<?xml version="1.0"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/></Relationships>',
    'xl/workbook.xml': '<?xml version="1.0" encoding="UTF-8"?><workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships"><sheets><sheet name="Lich su truy cap" sheetId="1" r:id="rId1"/></sheets></workbook>',
    'xl/_rels/workbook.xml.rels': '<?xml version="1.0"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/><Relationship Id="rId2" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/></Relationships>',
    'xl/styles.xml': '<?xml version="1.0"?><styleSheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"><fonts count="2"><font><sz val="11"/><name val="Calibri"/></font><font><b/><sz val="11"/><name val="Calibri"/></font></fonts><fills count="2"><fill><patternFill patternType="none"/></fill><fill><patternFill patternType="gray125"/></fill></fills><borders count="1"><border/></borders><cellStyleXfs count="1"><xf/></cellStyleXfs><cellXfs count="2"><xf fontId="0" fillId="0" borderId="0" xfId="0"/><xf fontId="1" fillId="0" borderId="0" xfId="0" applyFont="1"/></cellXfs><cellStyles count="1"><cellStyle name="Normal" xfId="0" builtinId="0"/></cellStyles></styleSheet>',
    'xl/worksheets/sheet1.xml': `<?xml version="1.0" encoding="UTF-8"?><worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"><sheetViews><sheetView workbookViewId="0"><pane ySplit="4" topLeftCell="A5" activePane="bottomLeft" state="frozen"/></sheetView></sheetViews><cols><col min="1" max="1" width="25" customWidth="1"/><col min="2" max="4" width="23" customWidth="1"/><col min="5" max="8" width="30" customWidth="1"/></cols><sheetData>${content}</sheetData><autoFilter ref="A4:H${Math.max(4, rows.length)}"/></worksheet>`
  });
}

export function downloadWorkbook(events, options) {
  const blob = new Blob([createWorkbook(events, options)], { type: 'application/vnd.openxmlformats-officedocument.spreadsheetml.sheet' });
  const url = URL.createObjectURL(blob), a = document.createElement('a');
  a.href = url; a.download = `access-control_${options.from}_${options.to}${options.mode === 'demo' ? '_MO-PHONG' : ''}.xlsx`;
  document.body.append(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 10000);
}
