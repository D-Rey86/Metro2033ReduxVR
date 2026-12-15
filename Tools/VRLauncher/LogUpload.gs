// Metro 2033 Redux VR: receives log reports from the VR launcher's Send Logs
// button and saves them in a Google Drive folder. Deploy as a web app:
// Execute as "Me", Who has access "Anyone". Put the /exec URL in
// defaultLogUploadUrl (LogUpload.h) or LogUploadUrl in metro2033vr-runtime.ini.

const FOLDER_NAME = 'Metro VR player logs';
const UPLOAD_KEY = 'metrovr-logs-v1';        // must match logUploadKey in LogUpload.h
const MAX_ZIP_BYTES = 25 * 1024 * 1024;
const MAX_UPLOADS_PER_HOUR = 60;
const EMAIL_ME = true;                        // email the script owner for each report
const MAX_ENTRY_BYTES = 16 * 1024 * 1024;

// The only files the launcher puts in a report. Anything else is rejected,
// so a direct post to this URL can't store arbitrary files.
const ALLOWED_ENTRIES = [
  /^report-info\.txt$/,
  /^mod-files\.csv$/,
  /^game-folder\.csv$/,
  /^logs\/(vr_compatibility_log|vr_compatibility_previous|vr_menu_settings|vr_equipment_layout|vr_weapon_aim_v1|d3d11_log)\.txt$/,
  /^logs\/(metro2033vr-runtime|d3dx)\.ini$/,
  /^logs\/Metro2033ReduxVR\.install\.json$/,
  /^logs\/MetroOFXR\/ofxr_bridge\.ini$/,
  /^logs\/vr_diagnostics\/[A-Za-z0-9_.-]{1,80}\.(txt|csv)$/,
  /^logs\/vr_perf\/[A-Za-z0-9_.-]{1,80}\.(txt|csv)$/,
  /^logs\/metro-config\/user(-[0-9]{1,2})?\.cfg$/,
];

function doPost(e) {
  try {
    if (!e || !e.postData || !e.postData.contents) return reply({ ok: false, error: 'No report was received.' });
    const request = JSON.parse(e.postData.contents);
    if (request.key !== UPLOAD_KEY) return reply({ ok: false, error: 'Unknown client.' });

    const lock = LockService.getScriptLock();
    if (!lock.tryLock(10000)) return reply({ ok: false, error: 'The server is busy. Try again in a minute.' });
    try {
      const cache = CacheService.getScriptCache();
      const hourKey = 'uploads-' + Math.floor(Date.now() / 3600000);
      const count = Number(cache.get(hourKey) || 0);
      if (count >= MAX_UPLOADS_PER_HOUR) {
        return reply({ ok: false, error: 'Too many reports right now. Try again in an hour.' });
      }
      cache.put(hourKey, String(count + 1), 3700);
    } finally {
      lock.releaseLock();
    }

    const bytes = Utilities.base64Decode(String(request.zip || ''));
    if (bytes.length < 22 || bytes.length > MAX_ZIP_BYTES) {
      return reply({ ok: false, error: 'The report is empty or too large.' });
    }
    if (bytes[0] !== 0x50 || bytes[1] !== 0x4b) return reply({ ok: false, error: 'The report is not a ZIP file.' });

    const problem = checkReport(Utilities.newBlob(bytes, 'application/zip', 'report.zip'), request.includeDump === true);
    if (problem) return reply({ ok: false, error: problem });

    const player = String(request.name || '').slice(0, 64);
    const safeName = player.replace(/[^A-Za-z0-9 _-]/g, '_').trim().slice(0, 32) || 'player';
    const ref = Utilities.getUuid().replace(/-/g, '').slice(0, 8).toUpperCase();
    const stamp = Utilities.formatDate(new Date(), Session.getScriptTimeZone(), 'yyyy-MM-dd HHmm');
    const file = reportFolder().createFile(
      Utilities.newBlob(bytes, 'application/zip', stamp + ' ' + ref + ' ' + safeName + '.zip'));
    file.setDescription('Player: ' + player + '\nReference: ' + ref);

    if (EMAIL_ME) {
      try {
        MailApp.sendEmail(Session.getEffectiveUser().getEmail(),
          'Metro VR log report ' + ref + ' from ' + safeName,
          'Player: ' + player + '\nReference: ' + ref + '\nFile: ' + file.getUrl());
      } catch (mailError) {
        // The report is saved even when the email quota is used up.
      }
    }
    return reply({ ok: true, ref: ref });
  } catch (err) {
    console.error(err);
    return reply({ ok: false, error: 'The server could not save the report.' });
  }
}

function doGet() {
  return reply({ ok: true, metroMinidumpV1: true });
}

// Returns an error message, or '' when the ZIP holds only launcher log files.
function checkReport(zip, includeDump) {
  let entries;
  try {
    entries = Utilities.unzip(zip);
  } catch (badZip) {
    return 'The report is not a valid ZIP file.';
  }
  if (!entries.length || entries.length > 60) return 'The report has an unexpected number of files.';
  let hasInfo = false, hasDump = false;
  for (const entry of entries) {
    const name = entry.getName();
    if (name === 'crash/MetroVR.dmp') {
      if (!includeDump || hasDump || !validMetroDump(entry.getBytes()))
        return 'Unexpected or invalid Metro VR minidump.';
      hasDump = true;
      continue;
    }
    if (!ALLOWED_ENTRIES.some(function (pattern) { return pattern.test(name); })) {
      return 'The report contains a file the launcher does not send: ' + name.slice(0, 80);
    }
    const data = entry.getBytes();
    if (data.length > MAX_ENTRY_BYTES) return 'A file in the report is too large.';
    for (let i = 0; i < data.length; i++) {
      if (data[i] === 0) return 'The report contains a file that is not text: ' + name.slice(0, 80);
    }
    if (name === 'report-info.txt') {
      hasInfo = entry.getDataAsString('UTF-8').indexOf('Metro 2033 Redux VR log report') === 0;
    }
  }
  if (includeDump && !hasDump) return 'The selected minidump is missing.';
  return hasInfo ? '' : 'The report is missing its report-info.txt.';
}

// Read only bounded directory entries. Apps Script Blob bytes are signed.
function validMetroDump(data) {
  function u32(i) {
    return ((data[i] & 255) | ((data[i + 1] & 255) << 8) |
        ((data[i + 2] & 255) << 16) | ((data[i + 3] & 255) << 24)) >>> 0;
  }
  if (data.length < 32 || data.length > 4 * 1024 * 1024 ||
      u32(0) !== 0x504d444d || (u32(4) & 65535) !== 42899 ||
      (u32(24) & ~0x200000) !== 0x480 || u32(28) !== 0) return false;
  const count = u32(8), directory = u32(12);
  if (count > 64 || directory < 32 || directory + count * 12 > data.length) return false;
  let marker = false, fault = 0, thread = 0, modules = false;
  for (let n = 0; n < count; ++n) {
    const entry = directory + n * 12;
    const type = u32(entry), length = u32(entry + 4), offset = u32(entry + 8);
    if (offset + length > data.length || type === 9 || type === 12) return false;
    if (type === 0x4d565201) {
      if (marker || length !== 10 || u32(offset) !== 0x7274654d ||
          u32(offset + 4) !== 0x2d52566f || data[offset + 8] !== 49 || data[offset + 9] !== 0)
        return false;
      marker = true;
    } else if (type === 6) {
      if (fault || length !== 168) return false;
      fault = u32(offset);
    } else if (type === 3) {
      if (thread || length !== 52 || u32(offset) !== 1) return false;
      thread = u32(offset + 4);
    } else if (type === 4) {
      if (modules || length < 112 || length !== 4 + 108 * u32(offset)) return false;
      modules = true;
    }
  }
  return marker && modules && fault !== 0 && fault === thread;
}

function reportFolder() {
  const properties = PropertiesService.getScriptProperties();
  const id = properties.getProperty('folderId');
  if (id) {
    try {
      const folder = DriveApp.getFolderById(id);
      if (!folder.isTrashed()) return folder;
    } catch (missing) {
      // Recreate below.
    }
  }
  const folder = DriveApp.createFolder(FOLDER_NAME);
  properties.setProperty('folderId', folder.getId());
  return folder;
}

function reply(value) {
  return ContentService.createTextOutput(JSON.stringify(value)).setMimeType(ContentService.MimeType.JSON);
}
