// Copia este archivo como config.js y pon la clave del usuario "webapp" de EMQX.
// config.js se publica con la web (la pagina del cliente tiene que conectarse
// sola al escanear el QR), asi que en EMQX limita "webapp" a los topicos dot/#.
window.DOT_CONFIG = {
  host: 's6a196fa.aka.eu-central-1.emqxsl.com',
  port: 8084,                 // MQTT por websockets con TLS
  username: 'webapp',
  password: 'PON_AQUI_LA_CLAVE',
  dotId: 'dot01',             // se puede cambiar con ?d=otro en la URL
  // Direccion publica de la web (p. ej. https://getnet-dot.netlify.app/).
  // Vacio = la de la pagina actual. Hace falta si el TPV se abre en local,
  // para que el QR del Dot apunte a la web publicada.
  publicUrl: '',
};
