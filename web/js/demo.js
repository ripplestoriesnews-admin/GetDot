// Datos de la demo. Todo lo especifico de cada demo (idioma, moneda, carta,
// textos del Dot) esta aqui; el resto de la web app es comun.
// Demo 1: cafeteria en Brasil, pago con Pix.
window.DOT_DEMO = {
  name: 'Demo 1 · Cafeteria',
  locale: 'pt-BR',
  currency: 'BRL',
  venue: 'Café Getnet',
  table: '7',                      // mesa por defecto del TPV
  waiter: 'Lucas',                 // camarero que usa el TPV (cabecera de Mesas)
  tables: ['3', '5', '7', '9', '12', '14'],  // salon de la vista Mesas (se anaden las que lleguen por eventos)
  payMethod: 'Pix',
  // Recibo (datos ficticios de demostracion, enmascarados como en un recibo real)
  merchant: { name: 'Café Getnet', cnpj: 'XX.XXX.XXX/0001-XX' },
  // Tarjeta de demostracion: se muestra ya rellena, el cliente no escribe datos
  demoCard: { brand: 'Visa', last4: '4242', holder: 'CLIENTE DEMO', exp: '12/29' },
  // Division de la cuenta: numero de partes permitido en la pagina de pago
  split: { min: 2, max: 10 },

  // Textos que el Dot muestra (se mandan en cada mensaje; el firmware no los tiene fijos)
  dot: {
    menuTitle: 'Cardápio',
    menuLines: ['Aponte a câmera', 'para ver o cardápio'],
    chargeTitle: 'Total a pagar',
    chargeQrTitle: 'Pague aqui',
    orderLabel: 'Pedido ',
  },

  // Carta: la ve el cliente y el TPV la usa para rellenar importe y concepto
  // (el importe y el concepto se pueden escribir libremente en el TPV).
  // icon: dibujo del producto en el catalogo del TPV; img: foto opcional (ruta o URL);
  // top: sale en la pestana "Mais vendidos".
  menu: [
    { section: 'Cafés', items: [
      { name: 'Espresso', price: 600, icon: '☕', top: true },
      { name: 'Café coado', price: 700, icon: '☕' },
      { name: 'Cappuccino', price: 1200, icon: '☕', top: true },
      { name: 'Latte', price: 1300, icon: '🥛' },
    ] },
    { section: 'Para acompanhar', items: [
      { name: 'Pão de queijo', price: 800, icon: '🧀', top: true },
      { name: 'Croissant', price: 1100, icon: '🥐' },
      { name: 'Bolo de cenoura', price: 1000, icon: '🍰', top: true },
    ] },
    { section: 'Bebidas', items: [
      { name: 'Suco de laranja', price: 1100, icon: '🍊' },
      { name: 'Água mineral', price: 500, icon: '💧' },
    ] },
  ],
};
