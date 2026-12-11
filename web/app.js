// Web installer of ESP32 Emu Loader: backs up the board, flashes loader-full-<version>.bin and
// restores a backup, from the browser over Web Serial (esptool-js). The images are published next
// to this page by .github/workflows/pages.yml, listed in versions.json.
import { ESPLoader, Transport } from './esptool-js/bundle.js';

const T = {
  title: ['web installer', 'instalador web', 'instalador web', 'installatore web', 'installateur web'],
  intro: [
    'Install ESP32 Emu Loader from your browser on one of the supported boards: Lilygo TTGO VGA32, ESPectrum, ESPectrum+, Olimex ESP32-SBC-FabGL or RobGo-RG+. Connect it with a USB cable and follow the four steps below; all the computer needs is the USB driver of the board.',
    'Instala ESP32 Emu Loader desde el navegador en una de las placas compatibles: Lilygo TTGO VGA32, ESPectrum, ESPectrum+, Olimex ESP32-SBC-FabGL o RobGo-RG+. Conéctala con un cable USB y sigue los cuatro pasos de abajo; en el ordenador solo hace falta el driver USB de la placa.',
    'Instala o ESP32 Emu Loader a partir do navegador numa das placas compatíveis: Lilygo TTGO VGA32, ESPectrum, ESPectrum+, Olimex ESP32-SBC-FabGL ou RobGo-RG+. Liga-a com um cabo USB e segue os quatro passos abaixo; no computador só é preciso o driver USB da placa.',
    'Installa ESP32 Emu Loader dal browser su una delle schede supportate: Lilygo TTGO VGA32, ESPectrum, ESPectrum+, Olimex ESP32-SBC-FabGL o RobGo-RG+. Collegala con un cavo USB e segui i quattro passi qui sotto; sul computer serve solo il driver USB della scheda.',
    'Installez ESP32 Emu Loader depuis le navigateur sur l’une des cartes prises en charge : Lilygo TTGO VGA32, ESPectrum, ESPectrum+, Olimex ESP32-SBC-FabGL ou RobGo-RG+. Branchez-la avec un câble USB et suivez les quatre étapes ci-dessous ; sur l’ordinateur, seul le pilote USB de la carte est nécessaire.',
  ],
  s1: ['Choose the version', 'Elige la versión', 'Escolhe a versão', 'Scegli la versione', 'Choisissez la version'],
  tests: [
    'also test versions',
    'también versiones de prueba',
    'também versões de teste',
    'anche versioni di prova',
    'aussi les versions de test',
  ],
  notes: ['Release notes', 'Notas de la versión', 'Notas da versão', 'Note di rilascio', 'Notes de version'],
  test: ['test version', 'versión de prueba', 'versão de teste', 'versione di prova', 'version de test'],
  noversions: [
    'No versions published yet.',
    'Aún no hay versiones publicadas.',
    'Ainda não há versões publicadas.',
    'Non ci sono ancora versioni pubblicate.',
    'Aucune version publiée pour l’instant.',
  ],
  loading: [
    'Loading the versions...',
    'Cargando las versiones...',
    'A carregar as versões...',
    'Caricamento delle versioni...',
    'Chargement des versions...',
  ],
  s2: [
    'Connect the board with its USB cable and choose its port',
    'Conecta la placa con su cable USB y elige su puerto',
    'Liga a placa com o seu cabo USB e escolhe a porta',
    'Collega la scheda con il suo cavo USB e scegli la porta',
    'Branchez la carte avec son câble USB et choisissez son port',
  ],
  sdout: [
    'I have taken the microSD card out of the board',
    'He sacado la tarjeta microSD de la placa',
    'Tirei o cartão microSD da placa',
    'Ho tolto la scheda microSD dalla scheda',
    'J’ai retiré la carte microSD de la carte',
  ],
  sdwhy: [
    'On the TTGO VGA32 and similar boards the card holds GPIO12, a pin the chip reads when it starts: with the card in, the flash gets the wrong voltage and backing up, installing or restoring can fail, or say it went well without writing anything.',
    'En la TTGO VGA32 y placas parecidas la tarjeta sujeta el GPIO12, un pin que el chip lee al arrancar: con la tarjeta puesta la flash recibe otra tensión y hacer la copia, instalar o restaurar puede fallar, o decir que ha ido bien sin escribir nada.',
    'Na TTGO VGA32 e placas parecidas o cartão segura o GPIO12, um pino que o chip lê ao arrancar: com o cartão posto a flash recebe outra tensão e fazer a cópia, instalar ou restaurar pode falhar, ou dizer que correu bem sem escrever nada.',
    'Sulla TTGO VGA32 e schede simili la microSD tiene il GPIO12, un pin che il chip legge all’avvio: con la microSD inserita la flash riceve un’altra tensione e il backup, l’installazione o il ripristino possono fallire, o dire che è andato tutto bene senza scrivere nulla.',
    'Sur la TTGO VGA32 et les cartes semblables, la microSD tient le GPIO12, une broche que la puce lit au démarrage : avec la microSD insérée, la flash reçoit une autre tension et la sauvegarde, l’installation ou la restauration peuvent échouer, ou dire que tout s’est bien passé sans rien écrire.',
  ],
  sdin: [
    'The flash did not take what was written: the microSD card is probably in the board. Take it out, connect again and repeat.',
    'La flash no ha guardado lo escrito: seguramente la tarjeta microSD está puesta. Sácala, vuelve a conectar y repítelo.',
    'A flash não guardou o que foi escrito: o cartão microSD deve estar na placa. Tira-o, volta a ligar e repete.',
    'La flash non ha conservato ciò che è stato scritto: probabilmente la microSD è inserita. Toglila, ricollega e ripeti.',
    'La flash n’a pas gardé ce qui a été écrit : la microSD est sans doute dans la carte. Retirez-la, reconnectez et recommencez.',
  ],
  connect: ['Connect', 'Conectar', 'Ligar', 'Collega', 'Connecter'],
  disconnect: ['Disconnect', 'Desconectar', 'Desligar', 'Scollega', 'Déconnecter'],
  driver: [
    'No port in the list? The board needs the driver of its USB chip: CH340 (TTGO VGA32 and most boards) or CP210x.',
    '¿No aparece el puerto? La placa necesita el driver de su chip USB: CH340 (TTGO VGA32 y la mayoría) o CP210x.',
    'A porta não aparece? A placa precisa do driver do seu chip USB: CH340 (TTGO VGA32 e a maioria) ou CP210x.',
    'La porta non compare? La scheda ha bisogno del driver del suo chip USB: CH340 (TTGO VGA32 e la maggior parte) o CP210x.',
    'Le port n’apparaît pas ? La carte a besoin du pilote de sa puce USB : CH340 (TTGO VGA32 et la plupart) ou CP210x.',
  ],
  s3: [
    'Back up the board (recommended)',
    'Haz una copia de la placa (recomendado)',
    'Faz uma cópia da placa (recomendado)',
    'Fai un backup della scheda (consigliato)',
    'Sauvegardez la carte (recommandé)',
  ],
  backup: ['Back up', 'Hacer copia', 'Fazer cópia', 'Backup', 'Sauvegarder'],
  backuphint: [
    'Reads the whole flash (about 2 minutes) and downloads it as a file: with it, Restore puts back what the board had.',
    'Lee toda la flash (unos 2 minutos) y la descarga como fichero: con ella, Restaurar devuelve lo que tenía la placa.',
    'Lê toda a flash (uns 2 minutos) e descarrega-a como ficheiro: com ela, Restaurar devolve o que a placa tinha.',
    'Legge tutta la flash (circa 2 minuti) e la scarica come file: con esso, Ripristina rimette ciò che aveva la scheda.',
    'Lit toute la flash (environ 2 minutes) et la télécharge comme fichier : avec lui, Restaurer remet ce qu’avait la carte.',
  ],
  s4: ['Install', 'Instala', 'Instala', 'Installa', 'Installez'],
  install: ['Install', 'Instalar', 'Instalar', 'Installa', 'Installer'],
  restore: [
    'Restore a backup...',
    'Restaurar una copia...',
    'Restaurar uma cópia...',
    'Ripristina un backup...',
    'Restaurer une sauvegarde...',
  ],
  installhint: [
    'Install erases the whole flash and writes the loader (about a minute).',
    'Instalar borra toda la flash y escribe el loader (un minuto más o menos).',
    'Instalar apaga toda a flash e escreve o loader (mais ou menos um minuto).',
    'Installa cancella tutta la flash e scrive il loader (circa un minuto).',
    'Installer efface toute la flash et écrit le loader (une minute environ).',
  ],
  log: ['Details', 'Detalles', 'Detalhes', 'Dettagli', 'Détails'],
  after: [
    'After installing, put the microSD card (FAT32) back in the board and switch it on: an empty card is enough, the loader makes its folders and loader.ini. The emulators are downloaded from the WiFi mode (W key in the menu), which offers the latest versions when the card has none. To add other versions, copy them to the card by hand: ',
    'Después de instalar, vuelve a poner la tarjeta microSD (FAT32) en la placa y enciéndela: vale una tarjeta vacía, el loader crea sus carpetas y loader.ini. Los emuladores se descargan desde el modo WiFi (tecla W en el menú), que ofrece las últimas versiones si la tarjeta no tiene ninguna. Para añadir otras versiones, cópialas a mano en la tarjeta: ',
    'Depois de instalar, volta a pôr o cartão microSD (FAT32) na placa e liga-a: serve um cartão vazio, o loader cria as suas pastas e o loader.ini. Os emuladores descarregam-se a partir do modo WiFi (tecla W no menu), que oferece as últimas versões se o cartão não tiver nenhuma. Para juntar outras versões, copia-as à mão para o cartão: ',
    'Dopo l’installazione, rimetti la scheda microSD (FAT32) nella scheda e accendila: basta una scheda vuota, il loader crea le sue cartelle e loader.ini. Gli emulatori si scaricano dalla modalità WiFi (tasto W nel menu), che offre le ultime versioni se la scheda non ne ha. Per aggiungere altre versioni, copiale a mano sulla scheda: ',
    'Après l’installation, remettez la carte microSD (FAT32) dans la carte et allumez-la : une carte vide suffit, le loader crée ses dossiers et loader.ini. Les émulateurs se téléchargent depuis le mode WiFi (touche W dans le menu), qui propose les dernières versions si la carte n’en a aucune. Pour ajouter d’autres versions, copiez-les à la main sur la carte : ',
  ],
  docs: [
    'how to prepare the card',
    'cómo preparar la tarjeta',
    'como preparar o cartão (em inglês)',
    'come preparare la scheda SD (in inglese)',
    'comment préparer la carte (en anglais)',
  ],
  independent: [
    'ESP32 Emu Loader is an independent project: the author of the emulators does not make it or give support for it. Problems with the loader go to the issues of its repository.',
    'ESP32 Emu Loader es un proyecto independiente: el autor de los emuladores no lo hace ni le da soporte. Los problemas con el loader, en las issues de su repositorio.',
    'O ESP32 Emu Loader é um projeto independente: o autor dos emuladores não o faz nem lhe dá suporte. Os problemas com o loader, nas issues do seu repositório.',
    'ESP32 Emu Loader è un progetto indipendente: l’autore degli emulatori non lo realizza né gli dà supporto. I problemi con il loader, nelle issue del suo repository.',
    'ESP32 Emu Loader est un projet indépendant : l’auteur des émulateurs ne le réalise pas et n’en assure pas le support. Les problèmes avec le loader, dans les issues de son dépôt.',
  ],
  noserial: [
    'This browser cannot reach the USB port: open this page with Chrome, Edge or Opera on a computer (Firefox, Safari and phones do not have Web Serial).',
    'Este navegador no puede usar el puerto USB: abre esta página con Chrome, Edge u Opera en un ordenador (Firefox, Safari y los móviles no tienen Web Serial).',
    'Este navegador não consegue usar a porta USB: abre esta página com o Chrome, Edge ou Opera num computador (o Firefox, o Safari e os telemóveis não têm Web Serial).',
    'Questo browser non può usare la porta USB: apri questa pagina con Chrome, Edge o Opera su un computer (Firefox, Safari e i telefoni non hanno Web Serial).',
    'Ce navigateur ne peut pas utiliser le port USB : ouvrez cette page avec Chrome, Edge ou Opera sur un ordinateur (Firefox, Safari et les téléphones n’ont pas Web Serial).',
  ],
  connecting: [
    'Connecting... if it does not answer, hold the BOOT button of the board while connecting.',
    'Conectando... si no responde, mantén pulsado el botón BOOT de la placa mientras conecta.',
    'A ligar... se não responder, mantém premido o botão BOOT da placa enquanto liga.',
    'Connessione... se non risponde, tieni premuto il pulsante BOOT della scheda durante la connessione.',
    'Connexion... si elle ne répond pas, maintenez le bouton BOOT de la carte pendant la connexion.',
  ],
  connected: ['Connected', 'Conectada', 'Ligada', 'Collegata', 'Connectée'],
  notesp32: [
    'This chip is %1, not an ESP32: this loader is for ESP32 boards with VGA.',
    'Este chip es %1, no un ESP32: este loader es para placas ESP32 con VGA.',
    'Este chip é %1, não um ESP32: este loader é para placas ESP32 com VGA.',
    'Questo chip è %1, non un ESP32: questo loader è per schede ESP32 con VGA.',
    'Cette puce est %1, pas un ESP32 : ce loader est pour les cartes ESP32 avec VGA.',
  ],
  small: [
    'The flash has %1 MB: the loader needs 4 MB.',
    'La flash tiene %1 MB: el loader necesita 4 MB.',
    'A flash tem %1 MB: o loader precisa de 4 MB.',
    'La flash ha %1 MB: il loader ne richiede 4 MB.',
    'La flash a %1 Mo : le loader a besoin de 4 Mo.',
  ],
  reading: [
    'Reading the flash...',
    'Leyendo la flash...',
    'A ler a flash...',
    'Lettura della flash...',
    'Lecture de la flash...',
  ],
  saved: [
    'Backup saved: %1',
    'Copia guardada: %1',
    'Cópia guardada: %1',
    'Backup salvato: %1',
    'Sauvegarde enregistrée : %1',
  ],
  downloading: [
    'Downloading %1...',
    'Descargando %1...',
    'A descarregar %1...',
    'Download di %1...',
    'Téléchargement de %1...',
  ],
  badsum: [
    'The file downloaded is not the one published (SHA-256): try again.',
    'El fichero descargado no es el publicado (SHA-256): vuelve a intentarlo.',
    'O ficheiro descarregado não é o publicado (SHA-256): tenta de novo.',
    'Il file scaricato non è quello pubblicato (SHA-256): riprova.',
    'Le fichier téléchargé n’est pas celui publié (SHA-256) : réessayez.',
  ],
  erasing: [
    'Erasing the flash...',
    'Borrando la flash...',
    'A apagar a flash...',
    'Cancellazione della flash...',
    'Effacement de la flash...',
  ],
  writing: ['Writing...', 'Escribiendo...', 'A escrever...', 'Scrittura...', 'Écriture...'],
  done: [
    'Done: the board restarts with ESP32 Emu Loader %1.',
    'Hecho: la placa se reinicia con ESP32 Emu Loader %1.',
    'Feito: a placa reinicia com o ESP32 Emu Loader %1.',
    'Fatto: la scheda si riavvia con ESP32 Emu Loader %1.',
    'Terminé : la carte redémarre avec ESP32 Emu Loader %1.',
  ],
  restored: [
    'Backup restored: the board restarts with what it had.',
    'Copia restaurada: la placa se reinicia con lo que tenía.',
    'Cópia restaurada: a placa reinicia com o que tinha.',
    'Backup ripristinato: la scheda si riavvia con ciò che aveva.',
    'Sauvegarde restaurée : la carte redémarre avec ce qu’elle avait.',
  ],
  toobig: [
    'That file is bigger than the flash of the board.',
    'Ese fichero es más grande que la flash de la placa.',
    'Esse ficheiro é maior do que a flash da placa.',
    'Questo file è più grande della flash della scheda.',
    'Ce fichier est plus grand que la flash de la carte.',
  ],
  sureinstall: [
    'The whole flash of the board will be erased and ESP32 Emu Loader %1 written. Without a backup, what it has now is lost. Go on?',
    'Se borrará toda la flash de la placa y se escribirá ESP32 Emu Loader %1. Sin una copia, lo que tiene ahora se pierde. ¿Seguir?',
    'Toda a flash da placa vai ser apagada e será escrito o ESP32 Emu Loader %1. Sem uma cópia, o que tem agora perde-se. Continuar?',
    'Tutta la flash della scheda verrà cancellata e verrà scritto ESP32 Emu Loader %1. Senza un backup, ciò che contiene ora andrà perso. Continuare?',
    'Toute la flash de la carte sera effacée et ESP32 Emu Loader %1 sera écrit. Sans sauvegarde, ce qu’elle contient est perdu. Continuer ?',
  ],
  surerestore: [
    'The whole flash of the board will be erased and %1 written. Go on?',
    'Se borrará toda la flash de la placa y se escribirá %1. ¿Seguir?',
    'Toda a flash da placa vai ser apagada e será escrito %1. Continuar?',
    'Tutta la flash della scheda verrà cancellata e verrà scritto %1. Continuare?',
    'Toute la flash de la carte sera effacée et %1 sera écrit. Continuer ?',
  ],
  yes: ['Yes, go on', 'Sí, seguir', 'Sim, continuar', 'Sì, continua', 'Oui, continuer'],
  no: ['Cancel', 'Cancelar', 'Cancelar', 'Annulla', 'Annuler'],
  error: ['Error: %1', 'Error: %1', 'Erro: %1', 'Errore: %1', 'Erreur : %1'],
  lost: [
    'The board stopped answering: check the cable and connect again.',
    'La placa ha dejado de responder: revisa el cable y vuelve a conectar.',
    'A placa deixou de responder: verifica o cabo e volta a ligar.',
    'La scheda ha smesso di rispondere: controlla il cavo e ricollega.',
    'La carte ne répond plus : vérifiez le câble et reconnectez.',
  ],
};
// Words of a text that link to a page: put in place of the word by texts()
const LINKS = {
  independent: {
    issues: 'https://github.com/bmo00/esp32-emu-loader/issues',
    issue: 'https://github.com/bmo00/esp32-emu-loader/issues',
  },
  driver: {
    CH340: 'https://www.wch-ic.com/downloads/CH341SER_ZIP.html',
    CP210x: 'https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers',
  },
};

const LANGS = ['en', 'es', 'pt', 'it', 'fr'];
let lang = LANGS.indexOf(localStorage.getItem('lang') || (navigator.language || 'en').slice(0, 2));
if (lang < 0) lang = 0;
const tr = (k, ...a) => (T[k] ? T[k][lang] : k).replace(/%(\d)/g, (m, n) => a[n - 1]);
const $ = id => document.getElementById(id);

let versions = null,
  transport = null,
  loader = null,
  flashBytes = 0,
  mac = '',
  busy = false;

function texts() {
  document.documentElement.lang = LANGS[lang];
  document.querySelectorAll('[data-t]').forEach(e => {
    const text = tr(e.dataset.t),
      links = LINKS[e.dataset.t];
    e.textContent = '';
    if (!links) return e.append(text);
    // the text in pieces, each linked word as a link that opens apart
    const words = Object.keys(links).sort((a, b) => b.length - a.length); // "issues" before "issue"
    for (const piece of text.split(new RegExp(`(${words.join('|')})`))) {
      if (!links[piece]) {
        e.append(piece);
        continue;
      }
      const a = document.createElement('a');
      a.href = links[piece];
      a.target = '_blank';
      a.rel = 'noopener';
      a.textContent = piece;
      e.append(a);
    }
  });
  $('lang').value = LANGS[lang];
  const a = document.createElement('a');
  a.href = `https://github.com/bmo00/esp32-emu-loader/blob/main/docs/${lang === 1 ? 'es' : 'en'}/sd-card.md`;
  a.textContent = tr('docs');
  document.querySelector('[data-t=after]').append(a);
  if (!('serial' in navigator)) {
    $('banner').textContent = tr('noserial');
    $('banner').classList.add('on');
  }
  fillVersions();
  if (loader) showBoard();
}

// ---- versions published next to the page
function shown() {
  return (versions || []).filter(v => $('tests').checked || !v.prerelease);
}
function fillVersions() {
  const sel = $('version'),
    keep = sel.value;
  sel.textContent = '';
  const list = shown();
  for (const v of list) {
    const o = document.createElement('option');
    o.value = v.tag;
    o.textContent = `${v.version}${v.prerelease ? ' (' + tr('test') + ')' : ''} - ${v.date}`;
    sel.append(o);
  }
  if (list.some(v => v.tag === keep)) sel.value = keep;
  if (!list.length) {
    const o = document.createElement('option');
    o.textContent = tr(versions ? 'noversions' : 'loading');
    sel.append(o);
  }
  notes();
  buttons();
}
function chosen() {
  return (versions || []).find(v => v.tag === $('version').value);
}
function notes() {
  const v = chosen(),
    p = $('notes');
  p.textContent = '';
  if (!v) return;
  const a = document.createElement('a');
  a.href = `https://github.com/bmo00/esp32-emu-loader/releases/tag/${v.tag}`;
  a.target = '_blank';
  a.textContent = tr('notes') + ' ' + v.version;
  p.append(a);
}

// ---- state on the page
const logBox = () => $('log');
const terminal = {
  clean() {
    logBox().textContent = '';
  },
  writeLine(d) {
    logBox().textContent += d + '\n';
    logBox().scrollTop = 1e9;
  },
  write(d) {
    logBox().textContent += d;
    logBox().scrollTop = 1e9;
  },
};
function state(text, cls = '') {
  const s = $('state');
  s.textContent = text;
  s.className = cls;
}
function progress(done, total) {
  const b = $('bar');
  b.hidden = total === null;
  if (total) b.value = Math.round((done * 100) / total);
}
function buttons() {
  const sdOut = $('sdout').checked; // the card in the board spoils what is read and written
  const on = !!loader && !busy && sdOut;
  $('connect').hidden = !!loader;
  $('disconnect').hidden = !loader;
  $('connect').disabled = busy || !('serial' in navigator) || !sdOut;
  $('disconnect').disabled = busy;
  $('backup').disabled = !on;
  $('install').disabled = !on || !chosen();
  $('restore').disabled = !on;
  $('version').disabled = busy;
}
function ask(text) {
  return new Promise(resolve => {
    const d = $('ask');
    $('askText').textContent = text;
    $('askYes').textContent = tr('yes');
    $('askNo').textContent = tr('no');
    $('askYes').onclick = () => {
      d.close();
      resolve(true);
    };
    $('askNo').onclick = () => {
      d.close();
      resolve(false);
    };
    d.oncancel = () => resolve(false);
    d.showModal();
  });
}
async function job(fn) {
  busy = true;
  buttons();
  try {
    await fn();
  } catch (e) {
    terminal.writeLine(String((e && e.stack) || e));
    state(tr('error', (e && e.message) || e), 'bad');
    if (/disconnect|lost|closed|NetworkError|break/i.test(String(e))) await drop();
  } finally {
    busy = false;
    progress(0, null);
    buttons();
  }
}

// ---- the board
function showBoard() {
  const chip = (loader.chip && loader.chip.CHIP_NAME) || '?';
  $('board').innerHTML = '';
  $('board').className = '';
  $('board').textContent = `${tr('connected')}: ${chip}${mac ? ' · ' + mac : ''} · flash ${flashBytes / 1048576} MB`;
}
async function connect() {
  const port = await navigator.serial.requestPort();
  await job(async () => {
    state(tr('connecting'));
    transport = new Transport(port, false);
    loader = new ESPLoader({ transport, baudrate: 460800, romBaudrate: 115200, terminal });
    await loader.main();
    const chip = (loader.chip && loader.chip.CHIP_NAME) || '';
    if (chip !== 'ESP32') {
      const name = chip || '?';
      await drop();
      throw new Error(tr('notesp32', name));
    }
    try {
      mac = await loader.chip.readMac(loader);
    } catch (e) {
      mac = '';
    }
    const id = await loader.readFlashId();
    const code = (id >> 16) & 0xff;
    flashBytes = code >= 0x12 && code <= 0x19 ? 1 << code : 4 * 1048576;
    if (flashBytes < 4 * 1048576) {
      const mb = flashBytes / 1048576;
      await drop();
      throw new Error(tr('small', mb));
    }
    showBoard();
    state('');
  });
}
async function drop() {
  try {
    if (transport) await transport.disconnect();
  } catch (e) {
    /* already gone */
  }
  transport = null;
  loader = null;
  mac = '';
  flashBytes = 0;
  $('board').textContent = '';
  buttons();
}
async function restart() {
  try {
    await loader.after('hard_reset');
  } catch (e) {
    /* the board restarts anyway */
  }
  await drop();
}

async function backup() {
  await job(async () => {
    state(tr('reading'));
    const data = await loader.readFlash(0, flashBytes, (packet, done, total) => progress(done, total));
    const name = `backup-${(mac || 'esp32').replace(/:/g, '')}-${new Date().toISOString().slice(0, 10)}.bin`;
    const a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([data], { type: 'application/octet-stream' }));
    a.download = name;
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 60000);
    state(tr('saved', name), 'ok');
  });
}

async function sha256hex(data) {
  const d = new Uint8Array(await crypto.subtle.digest('SHA-256', data));
  return [...d].map(b => b.toString(16).padStart(2, '0')).join('');
}

// whole flash: erased, then written at 0 and checked (MD5 computed by the chip). With the microSD card
// in, the flash may answer without doing anything: an erase of seconds that ends at once, or a wrong MD5.
const MIN_ERASE_MS = 3000;
async function write(data, done) {
  state(tr('erasing'));
  progress(0, 1);
  const started = Date.now();
  await loader.eraseFlash();
  if (Date.now() - started < MIN_ERASE_MS) throw new Error(tr('sdin'));
  state(tr('writing'));
  try {
    await loader.writeFlash({
      fileArray: [{ data, address: 0 }],
      flashMode: 'keep',
      flashFreq: 'keep',
      flashSize: 'keep',
      eraseAll: false,
      compress: true,
      reportProgress: (i, written, total) => progress(written, total),
      calculateMD5Hash: md5hex,
    });
  } catch (e) {
    throw /md5/i.test(String(e && e.message)) ? new Error(tr('sdin')) : e;
  }
  state(done, 'ok');
  await restart();
}

async function install() {
  const v = chosen();
  if (!v || !(await ask(tr('sureinstall', v.version)))) return;
  await job(async () => {
    state(tr('downloading', v.file.split('/').pop()));
    const r = await fetch(v.file, { cache: 'no-store' });
    if (!r.ok) throw new Error(`${v.file}: HTTP ${r.status}`);
    const data = new Uint8Array(await r.arrayBuffer());
    if (data.length !== v.size || (await sha256hex(data)) !== v.sha256) throw new Error(tr('badsum'));
    await write(data, tr('done', v.version));
  });
}

async function restore(file) {
  if (!file) return;
  if (file.size > flashBytes) {
    state(tr('toobig'), 'bad');
    return;
  }
  if (!(await ask(tr('surerestore', file.name)))) return;
  await job(async () => {
    const data = new Uint8Array(await file.arrayBuffer());
    await write(data, tr('restored'));
  });
}

// ---- MD5 (RFC 1321), for esptool-js to check what was written
function md5hex(bytes) {
  const S = [7, 12, 17, 22, 5, 9, 14, 20, 4, 11, 16, 23, 6, 10, 15, 21];
  const K = new Uint32Array(64);
  for (let i = 0; i < 64; i++) K[i] = Math.floor(Math.abs(Math.sin(i + 1)) * 4294967296);
  const n = bytes.length,
    size = (((n + 8) >>> 6) + 1) << 6;
  const buf = new Uint8Array(size);
  buf.set(bytes);
  buf[n] = 0x80;
  const view = new DataView(buf.buffer);
  view.setUint32(size - 8, (n << 3) >>> 0, true);
  view.setUint32(size - 4, Math.floor(n / 536870912), true);
  let a0 = 0x67452301,
    b0 = 0xefcdab89,
    c0 = 0x98badcfe,
    d0 = 0x10325476;
  const M = new Uint32Array(16);
  for (let off = 0; off < size; off += 64) {
    for (let j = 0; j < 16; j++) M[j] = view.getUint32(off + j * 4, true);
    let A = a0,
      B = b0,
      C = c0,
      D = d0;
    for (let i = 0; i < 64; i++) {
      let F, g;
      if (i < 16) {
        F = (B & C) | (~B & D);
        g = i;
      } else if (i < 32) {
        F = (D & B) | (~D & C);
        g = (5 * i + 1) % 16;
      } else if (i < 48) {
        F = B ^ C ^ D;
        g = (3 * i + 5) % 16;
      } else {
        F = C ^ (B | ~D);
        g = (7 * i) % 16;
      }
      F = (F + A + K[i] + M[g]) >>> 0;
      A = D;
      D = C;
      C = B;
      const s = S[(i >> 4) * 4 + (i & 3)];
      B = (B + ((F << s) | (F >>> (32 - s)))) >>> 0;
    }
    a0 = (a0 + A) >>> 0;
    b0 = (b0 + B) >>> 0;
    c0 = (c0 + C) >>> 0;
    d0 = (d0 + D) >>> 0;
  }
  return [a0, b0, c0, d0]
    .map(w => [0, 8, 16, 24].map(s => ((w >>> s) & 0xff).toString(16).padStart(2, '0')).join(''))
    .join('');
}

// ---- start
$('lang').onchange = () => {
  lang = LANGS.indexOf($('lang').value);
  localStorage.setItem('lang', LANGS[lang]);
  texts();
};
$('tests').onchange = fillVersions;
$('sdout').onchange = buttons;
$('version').onchange = () => {
  notes();
  buttons();
};
$('connect').onclick = () =>
  connect().catch(e => {
    if (e.name !== 'NotFoundError') state(tr('error', e.message), 'bad');
  });
$('disconnect').onclick = () => job(drop);
$('backup').onclick = backup;
$('install').onclick = install;
$('restore').onclick = () => $('restorefile').click();
$('restorefile').onchange = () => {
  const f = $('restorefile').files[0];
  $('restorefile').value = '';
  restore(f);
};
if ('serial' in navigator)
  navigator.serial.addEventListener('disconnect', () => {
    if (loader) {
      drop();
      state(tr('lost'), 'bad');
    }
  });
window.md5hex = md5hex; // checked by tools/installer_preview.js

texts();
fetch('versions.json', { cache: 'no-store' })
  .then(r => (r.ok ? r.json() : []))
  .catch(() => [])
  .then(list => {
    versions = (list || []).sort((a, b) => (b.date || '').localeCompare(a.date || ''));
    if (!versions.some(v => !v.prerelease) && versions.length) $('tests').checked = true;
    fillVersions();
  });
