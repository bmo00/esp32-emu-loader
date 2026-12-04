// Strings of the network app (UTF-8), in the order of Lang (main/i18n.h).
#pragma once
#include "i18n.h"

enum NStr {
  N_TITLE, N_CONNECTING, N_CONNECTED, N_FAILED, N_RECONNECTING, N_OWN_NETWORK, N_PASSWORD, N_OPEN_BROWSER,
  N_HELP, N_NETWORKS, N_SCANNING, N_NONE_FOUND, N_HIDDEN, N_ACCESS_POINT, N_LIST_HELP, N_NAME_PROMPT,
  N_PASS_PROMPT, N_INPUT_HELP, N_LAYOUT, N_RECEIVING, N_RECEIVED, N_DELETED, N_RENAMED, N_SENT, N_REJECTED,
  N_ERR_SAVE, N_NO_NETWORK, N_BACK, N_NO_MEMORY,
  N_UPDATING, N_LOADER_UPDATED, N_LOADER_FAILED, N_NETWORK_RECEIVED, N_REPAIRING, N_SENDING, N_REWRITING, N_RECEIVING_LOADER, N_RECEIVING_NETWORK, N_DOWNLOADING, N_COUNT
};

static const char * const NSTRINGS[N_COUNT][LANG_COUNT] = {
  { "WiFi transfer", "Transferencia WiFi", "Transferência WiFi", "Trasferimento WiFi", "Transfert WiFi" },
  { "Connecting to %s...", "Conectando a %s...", "A ligar a %s...", "Connessione a %s...", "Connexion à %s..." },
  { "Connected to %s", "Conectado a %s", "Ligado a %s", "Connesso a %s", "Connecté à %s" },
  { "Could not connect to %s", "No se pudo conectar a %s", "Não foi possível ligar a %s", "Impossibile connettersi a %s", "Impossible de se connecter à %s" },
  { "Connection lost, reconnecting...", "Conexión perdida, reconectando...", "Ligação perdida, a religar...", "Connessione persa, riconnessione...", "Connexion perdue, reconnexion..." },
  { "Own network: %s", "Red propia: %s", "Rede própria: %s", "Rete propria: %s", "Réseau propre : %s" },
  { "Password: %s", "Contraseña: %s", "Palavra-passe: %s", "Password: %s", "Mot de passe : %s" },
  { "Open in the browser:", "Abre en el navegador:", "Abra no navegador:", "Apri nel browser:", "Ouvrez dans le navigateur :" },
  { "N Networks     ESC Back to the menu", "N Redes     ESC Volver al menú", "N Redes     ESC Voltar ao menu", "N Reti     ESC Torna al menu", "N Réseaux     ESC Retour au menu" },
  { "Choose a WiFi network", "Elige una red WiFi", "Escolha uma rede WiFi", "Scegli una rete WiFi", "Choisissez un réseau WiFi" },
  { "Looking for networks...", "Buscando redes...", "A procurar redes...", "Ricerca reti...", "Recherche des réseaux..." },
  { "No networks found", "No se encuentran redes", "Nenhuma rede encontrada", "Nessuna rete trovata", "Aucun réseau trouvé" },
  { "Other network (hidden)...", "Otra red (oculta)...", "Outra rede (oculta)...", "Altra rete (nascosta)...", "Autre réseau (masqué)..." },
  { "Own network (access point)", "Red propia (punto de acceso)", "Rede própria (ponto de acesso)", "Rete propria (access point)", "Réseau propre (point d'accès)" },
  { "ENTER Choose   R Search again   ESC Back", "ENTER Elegir   R Buscar otra vez   ESC Volver", "ENTER Escolher   R Procurar   ESC Voltar", "ENTER Scegli   R Cerca ancora   ESC Indietro", "ENTRÉE Choisir   R Chercher   ESC Retour" },
  { "Network name", "Nombre de la red", "Nome da rede", "Nome della rete", "Nom du réseau" },
  { "Password of %s", "Contraseña de %s", "Palavra-passe de %s", "Password di %s", "Mot de passe de %s" },
  { "ENTER OK   ESC Cancel   TAB Show/hide", "ENTER Aceptar   ESC Cancelar   TAB Mostrar", "ENTER Aceitar   ESC Cancelar   TAB Mostrar", "ENTER OK   ESC Annulla   TAB Mostra", "ENTRÉE OK   ESC Annuler   TAB Afficher" },
  { "F2 Keyboard: %s", "F2 Teclado: %s", "F2 Teclado: %s", "F2 Tastiera: %s", "F2 Clavier : %s" },
  { "Receiving %s", "Recibiendo %s", "A receber %s", "Ricezione %s", "Réception de %s" },
  { "Received %s", "Recibido %s", "Recebido %s", "Ricevuto %s", "Reçu %s" },
  { "Deleted %s", "Borrado %s", "Apagado %s", "Eliminato %s", "Supprimé %s" },
  { "Renamed %s", "Renombrado %s", "Renomeado %s", "Rinominato %s", "Renommé %s" },
  { "Sent %s", "Enviado %s", "Enviado %s", "Inviato %s", "Envoyé %s" },
  { "Rejected %s", "Rechazado %s", "Rejeitado %s", "Rifiutato %s", "Refusé %s" },
  { "Could not save loader.ini", "No se pudo guardar loader.ini", "Não foi possível guardar loader.ini", "Impossibile salvare loader.ini", "Impossible d'enregistrer loader.ini" },
  { "No network chosen", "No hay ninguna red elegida", "Nenhuma rede escolhida", "Nessuna rete scelta", "Aucun réseau choisi" },
  { "Back to the menu...", "Volviendo al menú...", "A voltar ao menu...", "Ritorno al menu...", "Retour au menu..." },
  { "Not enough memory for WiFi", "No hay memoria para el WiFi", "Memória insuficiente para o WiFi", "Memoria insufficiente per il WiFi", "Mémoire insuffisante pour le WiFi" },
  { "Updating the loader %s, do not switch off", "Actualizando el loader %s, no apagues", "A atualizar o loader %s, não desligue", "Aggiornamento loader %s, non spegnere", "Mise à jour du loader %s, ne pas éteindre" },
  { "Loader updated to %s", "Loader actualizado a %s", "Loader atualizado para %s", "Loader aggiornato a %s", "Loader mis à jour : %s" },
  { "Loader %s NOT installed", "Loader %s NO instalado", "Loader %s NÃO instalado", "Loader %s NON installato", "Loader %s NON installé" },
  { "Network app %s received: restarting", "App de red %s recibida: reiniciando", "App de rede %s recebida: a reiniciar", "App di rete %s ricevuta: riavvio", "Appli réseau %s reçue : redémarrage" },
  { "Repairing the loader, do not switch off", "Reparando el loader, no apagues", "A reparar o loader, não desligue", "Riparazione del loader, non spegnere", "Réparation du loader, ne pas éteindre" },
  { "Sending %s", "Enviando %s", "A enviar %s", "Invio di %s", "Envoi de %s" },
  { "Rewriting %s", "Reescribiendo %s", "A reescrever %s", "Riscrittura di %s", "Réécriture de %s" },
  { "Receiving the loader %s", "Recibiendo el loader %s", "A receber o loader %s", "Ricezione del loader %s", "Réception du loader %s" },
  { "Receiving the network app %s", "Recibiendo la app de red %s", "A receber a app de rede %s", "Ricezione dell'app di rete %s", "Réception de l'appli réseau %s" },
  { "Downloading %s", "Descargando %s", "A descarregar %s", "Download di %s", "Téléchargement de %s" },
};
