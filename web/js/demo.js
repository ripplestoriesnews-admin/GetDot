// Datos de la demo. Todo lo especifico de cada demo (idioma, moneda, carta,
// textos del Dot) esta aqui; el resto de la web app es comun.
// Demo 1: cafeteria en Brasil, pago con Pix.
window.DOT_DEMO = {
  name: 'Demo 1 · Cafeteria',
  locale: 'pt-BR',
  currency: 'BRL',
  venue: 'Café Getnet',
  table: '7',                      // mesa por defecto del TPV
  payMethod: 'Pix',

  // Textos que el Dot muestra (se mandan en cada mensaje; el firmware no los tiene fijos)
  dot: {
    menuTitle: 'Cardápio',
    menuLines: ['Aponte a câmera', 'para ver o cardápio'],
    chargeTitle: 'Total a pagar',
    chargeQrTitle: 'Pague com Pix',
    orderLabel: 'Pedido ',
  },

  // Carta: la ve el cliente y el TPV la usa para rellenar importe y concepto
  // (el importe y el concepto se pueden escribir libremente en el TPV).
  menu: [
    { section: 'Cafés', items: [
      { name: 'Espresso', price: 600 },
      { name: 'Café coado', price: 700 },
      { name: 'Cappuccino', price: 1200 },
      { name: 'Latte', price: 1300 },
    ] },
    { section: 'Para acompanhar', items: [
      { name: 'Pão de queijo', price: 800 },
      { name: 'Croissant', price: 1100 },
      { name: 'Bolo de cenoura', price: 1000 },
    ] },
    { section: 'Bebidas', items: [
      { name: 'Suco de laranja', price: 1100 },
      { name: 'Água mineral', price: 500 },
    ] },
  ],
};
