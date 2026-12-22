// Libreria comun de la web app del Dot: conexion MQTT, modelo de la cuenta y
// mensajes hacia el Dot. Sin dependencias salvo mqtt.js (cargado antes).
//
// Topicos (dot/<id>/...):
//   cmd     comandos hacia el Dot (ver src/protocol/Protocol.h)
//   evt     eventos del Dot: menu_shown, bill_request, waiter_call, waiter_cancel, button, error
//   status  ultimo estado del Dot (retenido)
//   online  "1"/"0" (retenido)
//   order   la cuenta en curso (retenido). La comparten TPV, pagina de pago y control.
//   guests/<id>  presencia de cada movil en la pagina de pago (retenido, latido cada 15 s)
(function () {
  'use strict';

  const cfg = window.DOT_CONFIG || {};
  const demo = window.DOT_DEMO || { locale: 'es-ES', currency: 'EUR', dot: {}, menu: [] };
  const qs = new URLSearchParams(location.search);
  const dotId = qs.get('d') || cfg.dotId || 'dot01';
  const base = `dot/${dotId}/`;
  const topics = {
    cmd: base + 'cmd', evt: base + 'evt', status: base + 'status',
    online: base + 'online', order: base + 'order', guests: base + 'guests/',
  };

  // ---------- Utilidades ----------
  // Importe en centimos -> "R$ 12,50" segun la moneda de la demo
  const money = (c) => (c / 100).toLocaleString(demo.locale, {
    style: 'currency', currency: demo.currency, useGrouping: 'always',
  }).replace(/\u00a0/g, ' ');
  const newId = () => Math.random().toString(36).slice(2, 6).toUpperCase();
  const time = (t) => new Date(t).toLocaleTimeString(demo.locale, { hour: '2-digit', minute: '2-digit' });

  let actx = null;
  document.addEventListener('pointerdown', () => {
    try { actx = actx || new (window.AudioContext || window.webkitAudioContext)(); } catch (e) { /* sin audio */ }
  }, { once: true });
  function beep(pattern = [0, 0.22], freq = 880) {
    try {
      if (!actx) return;
      pattern.forEach((t) => {
        const o = actx.createOscillator(), g = actx.createGain();
        o.frequency.value = freq; g.gain.value = 0.18;
        o.connect(g); g.connect(actx.destination);
        o.start(actx.currentTime + t); o.stop(actx.currentTime + t + 0.14);
      });
    } catch (e) { /* sin audio */ }
  }
  function vibrate(p) { if (navigator.vibrate) navigator.vibrate(p); }

  function toast(text, kind = '') {
    let box = document.getElementById('toasts');
    if (!box) {
      box = document.createElement('div');
      box.id = 'toasts';
      document.body.appendChild(box);
    }
    const t = document.createElement('div');
    t.className = 'toast ' + kind;
    t.textContent = text;
    box.appendChild(t);
    setTimeout(() => t.classList.add('out'), 3200);
    setTimeout(() => t.remove(), 3600);
  }

  // ---------- Conexion ----------
  function connect(prefix) {
    const listeners = {};
    const bus = {
      dotId, topics,
      connected: false,
      online: null,       // Dot conectado al broker
      status: null,       // ultimo status del Dot
      order: undefined,   // undefined = aun no se sabe; null = no hay cuenta
      guests: {},         // presencia: id -> { order, at }
      on(ev, fn) { (listeners[ev] = listeners[ev] || []).push(fn); return bus; },
      emit(ev, ...a) {
        (listeners[ev] || []).forEach((f) => { try { f(...a); } catch (e) { console.error(e); } });
      },
      cmd: (o) => publish(topics.cmd, o, false),
      evt: (o) => publish(topics.evt, o, false),
      setOrder(o) {
        bus.order = o;
        bus.emit('order', o);
        return publish(topics.order, o, true);
      },
    };

    let client = null;
    function publish(topic, obj, retain) {
      if (!client || !client.connected) {
        bus.emit('error', 'Sin conexión con el servidor');
        return false;
      }
      client.publish(topic, obj == null ? '' : JSON.stringify(obj), { qos: 1, retain });
      return true;
    }

    const fail = (msg) => setTimeout(() => bus.emit('error', msg));
    if (!window.mqtt) { fail('No se ha podido cargar la librería MQTT'); return bus; }
    if (!cfg.password || /PON_AQUI/.test(cfg.password)) { fail('Falta la clave en js/config.js'); return bus; }

    client = mqtt.connect(`wss://${cfg.host}:${cfg.port || 8084}/mqtt`, {
      username: cfg.username,
      password: cfg.password,
      clientId: `${prefix}-${Math.random().toString(16).slice(2, 10)}`,
      clean: true, reconnectPeriod: 3000, connectTimeout: 10000,
    });
    bus.client = client;

    client.on('connect', () => {
      bus.connected = true;
      bus.emit('conn', true);
      client.subscribe(base + '#', { qos: 1 }, () => {
        // Los retenidos llegan justo tras suscribirse; si no hay cuenta, no llega nada
        setTimeout(() => {
          if (bus.order === undefined) { bus.order = null; bus.emit('order', null); }
          bus.emit('ready');
        }, 900);
      });
    });
    client.on('close', () => {
      if (bus.connected) { bus.connected = false; bus.emit('conn', false); }
    });
    client.on('error', (e) => bus.emit('error', e.message));
    client.on('message', (topic, payload) => {
      const kind = topic.slice(base.length);
      const text = payload.toString();
      if (kind.startsWith('guests/')) {
        const id = kind.slice(7);
        let g = null;
        if (text) { try { g = JSON.parse(text); } catch (e) { /* ignorar */ } }
        if (g && g.at) {
          // Restos de visitas antiguas: se borran del servidor
          if (Date.now() - g.at > GUEST_GC_MS) publish(topic, null, true);
          else bus.guests[id] = g;
        } else delete bus.guests[id];
        bus.emit('guests', bus.guests);
        return;
      }
      if (kind === 'online') {
        const was = bus.online;
        bus.online = text === '1';
        // Cada vez que el Dot entra en linea, le damos el enlace de la carta de esta web
        if (bus.online && !was && reachable()) bus.cmd(menuCmd('set_menu'));
        bus.emit('online', bus.online);
        return;
      }
      let j = null;
      if (text) { try { j = JSON.parse(text); } catch (e) { return; } }
      if (kind === 'status') { bus.status = j; bus.emit('status', j); }
      else if (kind === 'order') { bus.order = j; bus.emit('order', j); }
      else if (kind === 'evt' && j) bus.emit('evt', j);
      else if (kind === 'cmd' && j) bus.emit('cmd', j);
    });
    // Presencia: anuncia este movil en la cuenta orderId mientras la pagina este abierta
    bus.join = (orderId, id = 'g-' + newId() + newId()) => {
      const beat = () => {
        if (client && client.connected) publish(topics.guests + id, { order: orderId, at: Date.now() }, true);
      };
      client && client.on('connect', beat);
      beat();
      setInterval(beat, GUEST_BEAT_MS);
      const leave = () => { if (client && client.connected) client.publish(topics.guests + id, '', { qos: 0, retain: true }); };
      window.addEventListener('pagehide', leave);
      return { id, beat, leave };
    };
    // Personas conectadas ahora mismo a la cuenta orderId
    bus.guestsFor = (orderId) => Object.values(bus.guests)
      .filter((g) => g.order === orderId && Date.now() - g.at < GUEST_ALIVE_MS).length;
    return bus;
  }
  const GUEST_BEAT_MS = 15000, GUEST_ALIVE_MS = 45000, GUEST_GC_MS = 10 * 60 * 1000;

  // ---------- Cuenta ----------
  // Importes siempre en centimos.
  // concept: texto libre ("2x Cappuccino, 1x Pao de queijo"); people y tipPct opcionales
  // items: desglose opcional [{ name, qty, price }] (precio unitario en centimos)
  // split: null o { shares: N } cuando la mesa divide a partes iguales
  function newOrder({ table, base: amount, concept = '', people = 1, tipPct = 0, items = [] }) {
    const tip = Math.round(amount * tipPct / 100);
    const now = Date.now();
    return {
      id: newId(), table: String(table), concept: String(concept).trim(),
      items: items.filter((i) => i.qty > 0), split: null,
      people: Math.max(1, people | 0),
      base: amount, tipPct, tip, total: amount + tip,
      paid: 0, payments: [], status: 'open', created: now, updated: now,
    };
  }
  const pending = (o) => Math.max(0, o.total - o.paid);
  const perPerson = (o) => Math.ceil(o.total / Math.max(1, o.people));

  // Cuenta dividida: partes pagadas y lo que toca a la siguiente persona.
  // La parte se calcula sobre lo pendiente, asi los centimos sueltos cuadran solos.
  const shares = (o) => (o && o.split && o.split.shares > 1 ? o.split.shares : 0);
  const sharesPaid = (o) => {
    if (!shares(o)) return 0;
    if (o.status === 'paid') return shares(o);
    return Math.min(shares(o), o.payments.filter((p) => p.share).length);
  };
  const shareAmount = (o) => {
    const left = Math.max(1, shares(o) - sharesPaid(o));
    return Math.ceil(pending(o) / left);
  };
  // Codigo de venta con aspecto de identificador real (solo demo)
  const saleCode = () => {
    const h = (n) => Array.from({ length: n }, () => Math.floor(Math.random() * 16).toString(16)).join('');
    return `${h(8)}-${h(4)}-${h(4)}-${h(4)}-${h(12)}`;
  };

  // Devuelve [cuentaNueva, pago]. extra: { share, sim, card } se guarda en el pago.
  function addPayment(o, amount, method, by, extra = {}) {
    amount = Math.min(amount, pending(o));
    const p = { ref: newId() + newId().slice(0, 2), code: saleCode(), amount, method, by: by || '', at: Date.now(), ...extra };
    const paid = o.paid + amount;
    const next = {
      ...o, paid, payments: [...o.payments, p],
      status: paid >= o.total ? 'paid' : 'open', updated: Date.now(),
    };
    return [next, p];
  }

  function pageUrl(page, params) {
    const u = new URL(page, cfg.publicUrl || location.href);
    u.search = ''; u.hash = '';
    Object.entries(params).forEach(([k, v]) => u.searchParams.set(k, v));
    return u.toString();
  }
  const menuUrl = () => pageUrl('menu.html', { d: dotId });
  // Un movil no puede abrir enlaces a localhost: solo se los mandamos al Dot si la web es accesible
  const reachable = () => !!cfg.publicUrl ||
    (/^https?:$/.test(location.protocol) && !/^(localhost|127\.|\[::1\]$|0\.0\.0\.0$)/.test(location.hostname));

  const payUrl = (o) => pageUrl('p.html', { o: o.id, d: dotId });
  // QR de valoracion que el Dot muestra tras el pago: abre directo la pantalla de avaliacao e cupom.
  // f= en vez de o= (mismo largo que el de pago: el QR sale igual de grande en el Dot)
  const feedbackUrl = (o) => pageUrl('p.html', { f: o.id, d: dotId });

  // ---------- Mensajes al Dot ----------
  // Reparte el concepto en dos lineas para la pantalla del Dot (que recorta si no cabe)
  function conceptLines(concept) {
    const parts = String(concept || '').split(/\s*,\s*/).filter(Boolean);
    if (parts.length < 2) return [concept || '', ''];
    const half = Math.ceil(parts.length / 2);
    return [parts.slice(0, half).join(', '), parts.slice(half).join(', ')];
  }
  function chargeCmd(o) {
    const t = demo.dot || {};
    return {
      type: 'show_charge', order: o.id, table: o.table,
      title: t.chargeTitle, qr_title: t.chargeQrTitle,
      total: o.total, detail: conceptLines(o.concept), qr: payUrl(o),
      footer: (t.orderLabel || '') + o.id,
      shares: shares(o), shares_paid: sharesPaid(o),
    };
  }
  // Carta en el Dot: set_menu la guarda (el boton la muestra), show_menu la muestra ya
  function menuCmd(type = 'set_menu') {
    const t = demo.dot || {};
    return { type, qr: menuUrl(), title: t.menuTitle, detail: t.menuLines };
  }
  function progressCmd(o) {
    if (o.status === 'paid') return { type: 'payment_done', order: o.id, amount: o.total, feedback: feedbackUrl(o) };
    return {
      type: 'payment_update', order: o.id, total: o.total,
      paid: o.paid, pending: pending(o), qr: payUrl(o),
      shares: shares(o), shares_paid: sharesPaid(o),
    };
  }

  window.Dot = {
    cfg, demo, dotId, topics, connect,
    money, newId, time, beep, vibrate, toast,
    newOrder, pending, perPerson, addPayment, shares, sharesPaid, shareAmount, payUrl, feedbackUrl, menuUrl, reachable, chargeCmd, progressCmd, menuCmd,
  };
})();
