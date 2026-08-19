// This is a syntax validation helper
// We'll build the game by appending to this file
const fs = require('fs');
let code = '';
const file = process.argv[2];

function check() {
  try {
    new Function(code);
    return true;
  } catch(e) {
    console.log('SYNTAX ERROR at char ' + code.length + ':', e.message);
    return false;
  }
}

// Read and check file if provided
if (file) {
  code = fs.readFileSync(file, 'utf8');
  if (check()) console.log('OK');
}
