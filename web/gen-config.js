// Genera js/config.js al desplegar en Vercel, con la clave guardada como variable
// de entorno (Vercel > Settings > Environment Variables). Asi la clave no esta en git.
//   DOT_MQTT_PASSWORD  obligatoria: clave del usuario "webapp" de EMQX
//   DOT_MQTT_HOST, DOT_MQTT_USER, DOT_ID   opcionales
// Sin DOT_MQTT_PASSWORD, si ya hay un config.js con clave (despliegue con la CLI
// desde tu PC) se deja tal cual.
const fs = require('fs');
const path = require('path');

const out = path.join(__dirname, 'js', 'config.js');
const password = process.env.DOT_MQTT_PASSWORD;

if (!password) {
  if (fs.existsSync(out) && !/PON_AQUI/.test(fs.readFileSync(out, 'utf8'))) {
    console.log('gen-config: js/config.js ya existe, se usa tal cual');
    process.exit(0);
  }
  console.error('gen-config: falta la variable DOT_MQTT_PASSWORD (Vercel > Settings > Environment Variables)');
  process.exit(1);
}

const cfg = {
  host: process.env.DOT_MQTT_HOST || 's6a196fa.aka.eu-central-1.emqxsl.com',
  port: 8084, // MQTT por websockets con TLS
  username: process.env.DOT_MQTT_USER || 'webapp',
  password,
  dotId: process.env.DOT_ID || 'dot01',
  publicUrl: '', // vacio = la direccion de la propia pagina
};
fs.writeFileSync(out, '// Generado por gen-config.js durante el despliegue. No editar.\nwindow.DOT_CONFIG = ' + JSON.stringify(cfg, null, 2) + ';\n');
console.log('gen-config: js/config.js generado (host ' + cfg.host + ', usuario ' + cfg.username + ')');
