// ─── Clay custom function: live watchface preview on the settings page ──────
// Clay copies this function's source via .toString() and injects it into
// the generated config page's own script context (a plain webview, not our
// pkjs sandbox) — so it CANNOT use require() or reference anything outside
// its own body. Everything the preview needs (HTML, CSS, and the small
// amount of update logic) has to be self-contained here.
//
// All custom class names are prefixed "mtprev-" specifically to avoid
// collisions with Clay's own page styles, since generic names like ".tile"
// or ".row" are exactly the kind of thing a page framework would also use.
module.exports = function(minified) {
  var clayConfig = this;

  // ─── Settings page text translations ───────────────────────────────────────
  // Only two "text" blocks and the Save button carry translatable copy —
  // everything else on this page (labels, option names) comes from Clay's
  // own config.json values, which aren't localized here.
  //
  // Unlike the watch-side weekday labels, there's no ASCII-only constraint
  // here: this settings page is a full webview with normal web font/Unicode
  // support, so proper accented characters are used throughout. That
  // restriction only ever applied to text baked into a Pebble font resource.
  var CONFIG_I18N = {
    en: {
      dateOrderHelp: 'The weekday name still follows your watch\'s language setting — this only controls the day/month order below it. Useful since the Pebble app\'s language picker doesn\'t distinguish English regions (e.g. UK vs US), so "English" alone doesn\'t tell us which date order you actually use.',
      healthHelp: 'Steps and sleep are read directly from Pebble Health on your watch — no setup needed here. Just make sure Pebble Health is enabled in the Pebble app (Apps/Timeline tab).',
      save: 'Save'
    },
    fr: {
      dateOrderHelp: 'Le nom du jour suit toujours le réglage de langue de votre montre — ceci contrôle uniquement l\'ordre jour/mois ci-dessous. Utile car le sélecteur de langue de l\'application Pebble ne distingue pas les régions anglophones (ex. Royaume-Uni vs États-Unis), donc « Anglais » seul ne nous indique pas quel ordre de date vous utilisez réellement.',
      healthHelp: 'Les pas et le sommeil sont lus directement depuis Pebble Health sur votre montre — aucune configuration n\'est nécessaire ici. Assurez-vous simplement que Pebble Health est activé dans l\'application Pebble (onglet Apps/Timeline).',
      save: 'Enregistrer'
    },
    de: {
      dateOrderHelp: 'Der Wochentagsname folgt weiterhin der Spracheinstellung deiner Uhr — dies steuert nur die Tag/Monat-Reihenfolge unten. Nützlich, da die Sprachauswahl der Pebble-App nicht zwischen englischsprachigen Regionen unterscheidet (z. B. UK vs. USA), sodass „Englisch" allein uns nicht sagt, welches Datumsformat du tatsächlich verwendest.',
      healthHelp: 'Schritte und Schlaf werden direkt von Pebble Health auf deiner Uhr gelesen — hier ist keine Einrichtung nötig. Stelle nur sicher, dass Pebble Health in der Pebble-App aktiviert ist (Registerkarte Apps/Timeline).',
      save: 'Speichern'
    },
    es: {
      dateOrderHelp: 'El nombre del día de la semana sigue el idioma configurado en tu reloj — esto solo controla el orden día/mes de abajo. Es útil porque el selector de idioma de la app Pebble no distingue regiones de habla inglesa (p. ej. Reino Unido vs. EE. UU.), así que «Inglés» por sí solo no nos indica qué formato de fecha usas realmente.',
      healthHelp: 'Los pasos y el sueño se leen directamente desde Pebble Health en tu reloj — no es necesario configurar nada aquí. Solo asegúrate de que Pebble Health esté activado en la app Pebble (pestaña Apps/Timeline).',
      save: 'Guardar'
    },
    it: {
      dateOrderHelp: 'Il nome del giorno della settimana segue sempre l\'impostazione della lingua del tuo orologio — questo controlla solo l\'ordine giorno/mese qui sotto. Utile perché il selettore di lingua dell\'app Pebble non distingue le regioni anglofone (es. Regno Unito vs Stati Uniti), quindi «Inglese» da solo non ci dice quale formato data usi realmente.',
      healthHelp: 'Passi e sonno vengono letti direttamente da Pebble Health sul tuo orologio — nessuna configurazione necessaria qui. Assicurati solo che Pebble Health sia attivato nell\'app Pebble (scheda App/Timeline).',
      save: 'Salva'
    },
    nl: {
      dateOrderHelp: 'De naam van de weekdag volgt nog steeds de taalinstelling van je horloge — dit bepaalt alleen de dag/maand-volgorde hieronder. Handig omdat de taalkeuze in de Pebble-app geen onderscheid maakt tussen Engelstalige regio\'s (bijv. VK vs VS), waardoor "Engels" alleen niet aangeeft welke datumnotatie je daadwerkelijk gebruikt.',
      healthHelp: 'Stappen en slaap worden rechtstreeks van Pebble Health op je horloge gelezen — hier is geen instelling voor nodig. Zorg er alleen voor dat Pebble Health is ingeschakeld in de Pebble-app (tabblad Apps/Tijdlijn).',
      save: 'Opslaan'
    },
    pt: {
      dateOrderHelp: 'O nome do dia da semana continua a seguir a definição de idioma do seu relógio — isto controla apenas a ordem dia/mês abaixo. Útil porque o seletor de idioma da app Pebble não distingue regiões de língua inglesa (ex. Reino Unido vs. EUA), pelo que "Inglês" sozinho não nos diz qual formato de data realmente usa.',
      healthHelp: 'Os passos e o sono são lidos diretamente do Pebble Health no seu relógio — não é necessária qualquer configuração aqui. Certifique-se apenas de que o Pebble Health está ativado na app Pebble (separador Apps/Timeline).',
      save: 'Guardar'
    }
  };

  // The watchface's OWN icon font, embedded so the preview renders the exact
  // glyphs the watch does -- no CDN dependency, no drift from the baked
  // resource.
  var METROICONS_B64 = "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bgBzAABNZXRybyBJY29ucwAAVgBlAHIAcwBpAG8AbgAgADAAMAAxAC4AMAAwADAAAFZlcnNpb24gMDAxLjAwMAAATQBlAHQAcgBvAEkAYwBvAG4AcwAATWV0cm9JY29ucwAAAAACAAAAAAAA/7UAMgAAAAEAAAAAAAAAAAAAAAAAAAAAAEIAAAABAAIBAgEDAQQBBQEGAQcBCAEJAQoBCwEMAQ0BDgEPARABEQESARMBFAEVARYBFwEYARkBGgEbARwBHQEeAR8BIAEhASIBIwEkASUBJgEnASgBKQEqASsBLAEtAS4BLwEwATEBMgEzATQBNQE2ATcBOAE5AToBOwE8AT0BPgE/AA0Ed2FsawliZWQtY2xvY2sKYWlyLWZpbHRlcgV3YXRjaAVwaG9uZQtoZWFydC1wdWxzZQtmaXJlLWNpcmNsZQxzdW4td2lyZWxlc3MId2luZHNvY2sKbmF2aWdhdGlvbgh1bWJyZWxsYQhjYWxlbmRhcgZzY2hvb2waYXJyb3ctcmlnaHQtY2lyY2xlLW91dGxpbmUPdW1icmVsbGEtY2xvc2VkE3dlYXRoZXItc3Vuc2V0LWRvd24Rd2VhdGhlci1zdW5zZXQtdXAIbW9vbi1uZXcUbW9vbi13YXhpbmctY3Jlc2NlbnQSbW9vbi1maXJzdC1xdWFydGVyE21vb24td2F4aW5nLWdpYmJvdXMJbW9vbi1mdWxsE21vb24td2FuaW5nLWdpYmJvdXMRbW9vbi1sYXN0LXF1YXJ0ZXIUbW9vbi13YW5pbmctY3Jlc2NlbnQHbmF2MDAwMAduYXYwMjI1B25hdjA0NTAHbmF2MDY3NQduYXYwOTAwB25hdjExMjUHbmF2MTM1MAduYXYxNTc1B25hdjE4MDAHbmF2MjAyNQduYXYyMjUwB25hdjI0NzUHbmF2MjcwMAduYXYyOTI1B25hdjMxNTAHbmF2MzM3NRN3ZWF0aGVyLXN1bm55LWFsZXJ0FmFsZXJ0LW9jdGFncmFtLW91dGxpbmUNd2VhdGhlci1zdW5ueQx3ZWF0aGVyLWhhenkVd2VhdGhlci1wYXJ0bHktY2xvdWR5DndlYXRoZXItY2xvdWR5C3dlYXRoZXItZm9nFHdlYXRoZXItcGFydGx5LXJhaW55DXdlYXRoZXItcmFpbnkPd2VhdGhlci1wb3VyaW5nE3dlYXRoZXItc25vd3ktcmFpbnkNd2VhdGhlci1zbm93eRN3ZWF0aGVyLXNub3d5LWhlYXZ5EXdlYXRoZXItbGlnaHRuaW5nDHdlYXRoZXItaGFpbA13ZWF0aGVyLW5pZ2h0G3dlYXRoZXItbmlnaHQtcGFydGx5LWNsb3VkeQRzbW9nCmhhbmQtaGVhcnQNZmxvd2VyLXBvbGxlbgVtdXNpYwAAAAAAAf//AAIAAAABAAAAAOIuwukAAAAA5ss6UgAAAADm1BOsAAEAAAAMAAAAFgAAAAIAAQA+AD4AAQAEAAAAAgAAAAA=";

  // Mirrors ContentId in main.c. The index here IS the value the Clay select
  // sends to the watch, so the order is load-bearing.
  var TILE_CONTENT = [
    { t:"AQI",      dual:false, icon:"2", v:"Moderate" },
    { t:"STEPS",    dual:false, icon:"0", v:"5362" },
    { t:"SLEEP",    dual:false, icon:"1", v:"7h 23m" },
    { t:"MOON",     dual:false, icon:"D", v:"Waxing Gib" },
    { t:"RAIN",     dual:false, icon:":", v:"1hr: 20%" },
    { t:"AVG HR",   dual:false, icon:"5", v:"74 bpm" },
    { t:"CALORIES", dual:false, icon:"6", v:"1847 cal" },
    { t:"WEEKNR",   dual:true,  l1i:";", l1v:"37", l2i:"<", l2v:"05" },
    { t:"SUNSET",   dual:true,  l1i:"@", l1v:"07:14", l2i:"?", l2v:"20:03" },
    { t:"WIND",     dual:false, icon:"U", v:"12 km/h" },
    { t:"UV",       dual:false, icon:"7", v:"3 : Moderate" },
    { t:"UV/SMOG",  dual:true,  l1i:"7", l1v:"3", l2i:"p", l2v:"68" },
    { t:"BATT",     dual:true,  l1i:"3", l1v:"96%", l2i:"4", l2v:"73%" },
    { t:"RHR",      dual:false, icon:"q", v:"58 bpm" },
    { t:"HRM",      dual:true,  l1i:"5", l1v:"74", l2i:"q", l2v:"58" },
    // 15: the title is the place name, not a fixed label, so the sample uses
    // one long enough to show that it ellipsises.
    { t:"Amsterdam", dual:false, icon:"d", v:"18° (16°)", raw:true },
    { t:"POLLEN",   dual:false, icon:"r", v:"V high" }
  ];

  // Which plugin source each tile needs, by ContentId. A tile whose source is
  // not installed can never show anything, so it is dropped from the pickers
  // rather than offered and then left on "--" -- same reasoning as the
  // heart-rate options on Basalt. Anything absent from this map always works:
  // steps, sleep, calories and heart rate come from the watch, and moon phase,
  // week numbers and battery are computed or read locally.
  var AVAIL_WEATHER = 1, AVAIL_AIR = 2, AVAIL_POLLEN = 4,
      AVAIL_MUSIC = 8, AVAIL_CAL = 16, AVAIL_CLAUDE = 32;
  var TILE_NEEDS = {
    '0':  AVAIL_AIR,       // Air quality
    '4':  AVAIL_WEATHER,   // Rain
    '8':  AVAIL_WEATHER,   // Sunrise/sunset
    '9':  AVAIL_WEATHER,   // Wind
    '10': AVAIL_WEATHER,   // UV index
    '11': AVAIL_AIR,       // UV / Smog -- half the tile is ozone
    '15': AVAIL_WEATHER,   // Weather
    '16': AVAIL_POLLEN     // Pollen
  };
  var WIDE_NEEDS = { '0': AVAIL_WEATHER, '1': AVAIL_MUSIC, '2': AVAIL_CAL,
                     '3': AVAIL_CLAUDE };

  var previewHtml =
    '<style>' +
    '@font-face { font-family:"MetroIcons"; src:url(data:font/ttf;base64,' + METROICONS_B64 + ') format("truetype"); }' +
    '.mtprev-configurable { outline:1px solid #e51400; outline-offset:-1px; }' +
    '.mtprev-t2row { display:flex; align-items:center; justify-content:flex-start; gap:5px; margin-top:2px; }' +
    '.mtprev-t2icon { font-family:"MetroIcons"; font-size:13px; opacity:0.9; }' +
    '.mtprev-t2val { font-family:"Segoe UI",Arial,sans-serif; font-size:14px; font-weight:600; }' +
    '.mtprev-wrap { display:flex; flex-direction:column; align-items:center; padding:14px 0 18px; }' +
    '.mtprev-shell { --acc:#f0a30a; background:#1c1c1c; border-radius:18px; border:2.5px solid #3a3a3a; padding:11px; position:relative; width:222px; box-shadow:0 6px 24px rgba(0,0,0,0.4); }' +
    '.mtprev-btn { position:absolute; background:#444; border-radius:0 3px 3px 0; }' +
    '.mtprev-btn-r1 { right:-6px; top:24px; width:5px; height:18px; }' +
    '.mtprev-btn-r2 { right:-6px; top:48px; width:5px; height:18px; }' +
    '.mtprev-btn-r3 { right:-6px; top:72px; width:5px; height:14px; }' +
    '.mtprev-btn-l  { left:-6px;  top:42px; width:5px; height:24px; border-radius:3px 0 0 3px; }' +
    '.mtprev-screen { width:200px; height:228px; background:#000; border-radius:4px; overflow:hidden; position:relative; transition:background 0.15s; }' +
    '.mtprev-shell.mtprev-light .mtprev-screen { background:#fff; }' +
    '.mtprev-grid { position:absolute; top:0; left:0; width:200px; height:200px; display:flex; flex-direction:column; gap:4px; padding:4px; }' +
    '.mtprev-row { display:flex; flex-direction:row; gap:4px; height:64px; flex-shrink:0; }' +
    '.mtprev-tile-wrap { flex-shrink:0; height:64px; }' +
    '.mtprev-tile-wrap.sq  { width:64px; }' +
    '.mtprev-tile-wrap.dbl { width:132px; }' +
    '.mtprev-tile { width:100%; height:100%; background:var(--acc); border-radius:2px; overflow:hidden; }' +
    // width is calc()'d rather than 100% because these boxes are content-box:
    // a plain width:100% plus the 7px side padding makes the face 14px WIDER
    // than its tile, which pushes the value's clipping boundary 7px past the
    // tile edge. The ellipsis then never fires for a value that overflows by
    // less than that, and .mtprev-tile's overflow:hidden chops it mid-glyph
    // instead. Height is deliberately left at 100% so the vertical spacing
    // stays exactly as tuned.
    // Right padding is 2px, not 7px, to mirror the watch: draw_template_single
    // gives the value `inner.size.w + px - T1_VAL_RIGHT_INSET`, i.e. it borrows
    // back the tile's right padding and stops 2px short of the edge. Keeping
    // 7px here would ellipsise values that fit perfectly well on the watch.
    // The 7px LEFT padding is untouched, so nothing shifts position.
    '.mtprev-face { width:calc(100% - 9px); height:100%; display:flex; flex-direction:column; padding:6px 2px 5px 7px; color:#fff; transition:color 0.15s; }' +
    '.mtprev-shell.mtprev-light .mtprev-face { color:#000; }' +
    '#mtprev-t-time .mtprev-face { justify-content:center; }' +
    '.mtprev-time-num { font-family:"Segoe UI",Arial,sans-serif; font-size:44px; font-weight:100; letter-spacing:-2px; line-height:1; }' +
    '#mtprev-t-date .mtprev-face { justify-content:center; gap:2px; }' +
    '.mtprev-date-dow { font-family:"Segoe UI",Arial,sans-serif; font-size:16px; font-weight:300; line-height:1; }' +
    '.mtprev-date-dmy { font-family:"Segoe UI",Arial,sans-serif; font-size:14px; font-weight:600; opacity:0.9; line-height:1; }' +
    '#mtprev-t-slot-a .mtprev-face { justify-content:space-between; }' +
    // The watch draws every one of these with GTextOverflowModeTrailingEllipsis
    // in a fixed-height box, so a value too wide for the tile is cut off with
    // an ellipsis -- it never wraps to a second line, because there is no
    // second line to wrap to. .mtprev-clip reproduces that; without it the
    // browser helpfully wraps instead, which is the one way the preview can
    // disagree with the watch about what a tile looks like.
    '.mtprev-clip { white-space:nowrap; overflow:hidden; text-overflow:ellipsis; min-width:0; }' +
    '.mtprev-lbl { font-family:"Segoe UI",Arial,sans-serif; font-size:7px; font-weight:700; opacity:0.6; text-transform:uppercase; letter-spacing:0.5px; }' +
    '.mtprev-val { font-family:"Segoe UI",Arial,sans-serif; font-size:14px; font-weight:600; line-height:1; }' +
    // Overrides the side padding, so it must restate width to match -- see
    // the .mtprev-face note above.
    // The wide tile draws one of three things now, so its face is rendered by
    // JS like the four slots are. Only the weather variant wants the row
    // layout and the symmetrical padding; music and calendar are ordinary
    // column faces, so the override is scoped to a modifier class rather than
    // to the tile id.
    '#mtprev-t-wthr .mtprev-face.mtprev-wide-wthr { flex-direction:row; align-items:center; justify-content:space-around; padding:6px 10px; width:calc(100% - 20px); }' +
    // NOTE: no justify-content here. .mtprev-face is 75px tall inside a 64px
    // tile (height:100% plus 11px of content-box padding), which the square
    // tiles get away with because their label and rows live inside ONE
    // injected child -- space-between has a single item to place, so it goes
    // to the top and everything stacks naturally. The wide faces put their
    // rows directly on .mtprev-face, so space-between would spread them over
    // the full 75px and push the last line out of the tile. They stack from
    // the top instead, at the Y positions main.c actually uses.
    '.mtprev-wthr-icon { font-family:"MetroIcons"; font-size:32px; line-height:1; }' +
    '.mtprev-wthr-temps { display:flex; flex-direction:column; align-items:flex-start; gap:2px; }' +
    '.mtprev-wthr-high { font-family:"Segoe UI",Arial,sans-serif; font-size:20px; font-weight:300; line-height:1; }' +
    // The apparent temperature follows the current one in the smaller value
    // font, matching draw_wide_weather().
    '.mtprev-wthr-feels { font-family:"Segoe UI",Arial,sans-serif; font-size:13px; font-weight:400; opacity:0.85; }' +
    '.mtprev-wthr-low { font-family:"Segoe UI",Arial,sans-serif; font-size:14px; font-weight:300; opacity:0.75; line-height:1; }' +
    // Music and calendar put their icon in the TITLE row; the label keeps
    // .mtprev-lbl so it matches every other tile heading.
    //
    // The face has 53px of content (64px tile less 6px top and 5px bottom
    // padding), and every row here is given an explicit height that adds up to
    // it. Left to the content's own height the icon -- much taller than the
    // 7px label beside it -- pushed the last line past the tile, where
    // .mtprev-tile's overflow:hidden cut it in half.
    // The icon column is a fixed 18px plus a 5px gap, so the title text starts
    // at 23px -- T2_LABEL_W on Emery. The calendar's times and description
    // line up with that text rather than with the tile edge, which is what
    // keeps them clear of the icon hanging down out of the title row.
    '.mtprev-widetitle { display:flex; align-items:center; gap:5px; height:11px; }' +
    '.mtprev-widetitle .mtprev-t2icon { font-size:11px; line-height:1; width:18px; flex:0 0 18px; }' +
    // The face's content starts 6px down in a 64px tile, so the 58px that
    // remains visible maps 1:1 onto Emery's 58px inner height -- which means
    // every offset below is literally the constant from main.c.
    // CAL_TIMES_Y 14, so 14 - 11 = 3.
    '.mtprev-cal-times { font-family:"Segoe UI",Arial,sans-serif; font-size:14px; font-weight:600; line-height:1; margin-top:3px; margin-left:23px; }' +
    // CAL_DESC_Y 32, so 32 - (14 + 14) = 4. Two lines at CAL_DESC_LH 13 end
    // at 58, exactly as on the watch. Clamped to two lines then ellipsis --
    // what wrap_break() plus a trailing-ellipsis second line produces.
    '.mtprev-cal-desc { font-family:"Segoe UI",Arial,sans-serif; font-size:10px; font-weight:400; line-height:13px;' +
      ' margin-top:4px; margin-left:23px; height:26px; display:-webkit-box; -webkit-line-clamp:2; -webkit-box-orient:vertical; overflow:hidden; }' +
    // Music: the two lines sit on template 2's own Y positions, which is what
    // makes them line up with a dual square tile beside them.
    '.mtprev-music-l1, .mtprev-music-l2 { font-family:"Segoe UI",Arial,sans-serif;' +
      ' font-size:14px; font-weight:600; line-height:1; }' +
    '.mtprev-music-l1 { margin-top:11px; }' +   // T2_LINE1_Y 22 - title row 11
    '.mtprev-music-l2 { margin-top:4px; }' +    // T2_LINE2_Y 40 - (22 + 14)
    // Claude usage: the same two line positions as music, each preceded by a
    // gauge. The track spans 90% of the tile and is centred on it, so it
    // reaches past the face's own padding -- hence the negative margin.
    '.mtprev-cu-track { position:relative; height:3px; background:rgba(0,0,0,0.55);' +
      ' width:118px; margin-left:-4px; }' +
    '.mtprev-cu-fill { position:absolute; left:0; top:0; bottom:0; background:#FFF; }' +
    '.mtprev-cu-row { display:flex; justify-content:space-between;' +
      ' font-family:"Segoe UI",Arial,sans-serif; font-size:14px; font-weight:600; line-height:1; }' +
    '.mtprev-cu-g1 { margin-top:8px; }' +   // gauge 23 - title row 11, less 4 of its own
    '.mtprev-cu-g2 { margin-top:4px; }' +
    // The small weather tile's title is a place name, so it is the one tile
    // heading that must NOT be upper-cased.
    '.mtprev-lbl.mtprev-lbl-raw { text-transform:none; }' +
    '#mtprev-t-slot-b .mtprev-face, #mtprev-t-slot-c .mtprev-face { justify-content:space-between; }' +
    '#mtprev-t-slot-d .mtprev-face { justify-content:space-between; }' +
    // Template 1 centres its icon across the WHOLE tile on the watch:
    // draw_template_single() centres it in `inner`, and `inner` is the tile
    // inset by TILE_PAD_X on both sides, so its centre is the tile's centre.
    //
    // Two things were stopping that here. The span's parent is the injected
    // #mtprev-face-* div, not .mtprev-face itself, so it is an ordinary inline
    // box rather than a flex item -- it shrink-wraps to the glyph, and
    // text-align has nothing left to centre. And .mtprev-face's padding is
    // deliberately lopsided (7px left, 2px right) so the value line can borrow
    // the right-hand padding back, which would offset a centred icon by 2.5px.
    // display:block fixes the first; the negative margins undo the second by
    // spanning the padding, and must stay in step with it.
    '.mtprev-icon { font-family:"MetroIcons"; font-size:20px; opacity:0.9; line-height:1;' +
      ' display:block; margin:0 -2px 0 -7px; text-align:center; }' +
    '.mtprev-nav-arrow { position:absolute; bottom:7px; right:9px; width:14px; height:14px; }' +
    '.mtprev-nav-arrow svg polygon { fill:#fff; }' +
    '.mtprev-shell.mtprev-light .mtprev-nav-arrow svg polygon { fill:#000; }' +
    '.mtprev-caption { font-family:"Segoe UI",Arial,sans-serif; font-size:11px; color:#888; margin-top:8px; }' +
    // Collapsible sections. The chevron is a ::after on Clay's own heading
    // component rather than an injected element, so the heading's markup is
    // left exactly as Clay built it.
    '.mtsec-head { cursor:pointer; -webkit-user-select:none; user-select:none; }' +
    '.mtsec-head::after { content:"\\25BE"; position:absolute; right:14px; top:50%;' +
      ' margin-top:-2px; font-size:13px; opacity:0.45; -webkit-transition:-webkit-transform 0.15s;' +
      ' transition:transform 0.15s; }' +
    '.mtsec-head.mtsec-closed::after { -webkit-transform:rotate(-90deg); transform:rotate(-90deg); }' +
    '</style>' +
    '<div class="mtprev-wrap">' +
      '<div class="mtprev-shell" id="mtprev-shell">' +
        '<div class="mtprev-btn mtprev-btn-r1"></div>' +
        '<div class="mtprev-btn mtprev-btn-r2"></div>' +
        '<div class="mtprev-btn mtprev-btn-r3"></div>' +
        '<div class="mtprev-btn mtprev-btn-l"></div>' +
        '<div class="mtprev-screen">' +
          '<div class="mtprev-grid">' +
            '<div class="mtprev-row">' +
              '<div class="mtprev-tile-wrap dbl" id="mtprev-t-time"><div class="mtprev-tile"><div class="mtprev-face">' +
                '<div class="mtprev-time-num" id="mtprev-disp-time">19:24</div>' +
              '</div></div></div>' +
              '<div class="mtprev-tile-wrap sq" id="mtprev-t-date"><div class="mtprev-tile"><div class="mtprev-face">' +
                '<div class="mtprev-date-dow" id="mtprev-disp-day">WED</div>' +
                '<div class="mtprev-date-dmy" id="mtprev-disp-date">12/08</div>' +
              '</div></div></div>' +
            '</div>' +
            '<div class="mtprev-row">' +
              '<div class="mtprev-tile-wrap sq mtprev-configurable" id="mtprev-t-slot-a"><div class="mtprev-tile"><div class="mtprev-face">' +
                '<div id="mtprev-face-a"></div>' +
              '</div></div></div>' +
              '<div class="mtprev-tile-wrap dbl mtprev-configurable" id="mtprev-t-wthr"><div class="mtprev-tile">' +
                '<div class="mtprev-face mtprev-wide-wthr" id="mtprev-face-wide"></div>' +
              '</div></div>' +
            '</div>' +
            '<div class="mtprev-row">' +
              '<div class="mtprev-tile-wrap sq mtprev-configurable" id="mtprev-t-slot-b"><div class="mtprev-tile"><div class="mtprev-face">' +
                '<div id="mtprev-face-b"></div>' +
              '</div></div></div>' +
              '<div class="mtprev-tile-wrap sq mtprev-configurable" id="mtprev-t-slot-c"><div class="mtprev-tile"><div class="mtprev-face">' +
                '<div id="mtprev-face-c"></div>' +
              '</div></div></div>' +
              '<div class="mtprev-tile-wrap sq mtprev-configurable" id="mtprev-t-slot-d"><div class="mtprev-tile"><div class="mtprev-face">' +
                '<div id="mtprev-face-d"></div>' +
              '</div></div></div>' +
            '</div>' +
          '</div>' +
          '<div class="mtprev-nav-arrow">' +
            '<svg viewBox="0 0 20 20" xmlns="http://www.w3.org/2000/svg">' +
              '<polygon points="0,8 10,8 10,0 20,10 10,20 10,12 0,12"/>' +
            '</svg>' +
          '</div>' +
        '</div>' +
      '</div>' +
      '<div class="mtprev-caption">Live preview</div>' +
    '</div>';

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    // Insert the preview at the very top of the page, above every config
    // section, so it's visible immediately without scrolling while the
    // person changes settings below it.
    var container = document.createElement('div');
    container.innerHTML = previewHtml;
    document.body.insertBefore(container, document.body.firstChild);

    // ─── Collapsible sections ──────────────────────────────────────────────
    // Clay has no collapsible section and no way to add one from config.json:
    // clay-config.js renders `type:"section"` as a bare <div class="section">
    // and recurses into its items -- the section is never a ClayItem, so it
    // has no id, no attributes and nothing to hook. Doing it here keeps
    // config.json portable and costs the watch nothing.
    //
    // The Save button and the health note sit at the TOP level of config.json,
    // outside every section, so collapsing can never hide them.
    var SECTIONS_OPEN = ['Live Tile picker', 'Wide tile'];   // headings left expanded

    Array.prototype.forEach.call(document.querySelectorAll('.section'), function(sec) {
      var head = sec.querySelector('.component-heading');
      // Only a section whose heading comes first can be collapsed from it.
      if (!head || head !== sec.firstElementChild) return;

      // Everything after the heading becomes the collapsible body. Moving the
      // nodes rather than hiding them one by one means Clay's own
      // ".component ~ .component" spacing rules stay intact inside.
      var body = document.createElement('div');
      while (head.nextSibling) body.appendChild(head.nextSibling);
      sec.appendChild(body);

      var open = SECTIONS_OPEN.indexOf((head.textContent || '').trim()) !== -1;
      head.className += ' mtsec-head';

      function apply() {
        body.style.display = open ? '' : 'none';
        head.className = head.className.replace(/\s*mtsec-closed/g, '') +
                         (open ? '' : ' mtsec-closed');
      }
      head.onclick = function() { open = !open; apply(); };
      apply();
    });

    // ─── Week number source: show only the input that applies ──────────────
    // config.json can't express "show this item when that toggle is on", so
    // the date picker and the CSV URL are both declared and one is hidden
    // here. Hiding rather than disabling keeps whichever value you typed, so
    // flipping back and forth doesn't lose the other one.
    (function() {
      var srcItem  = clayConfig.getItemByMessageKey('week_use_csv');
      var dateItem = clayConfig.getItemByMessageKey('week_ref_date');
      var urlItem  = clayConfig.getItemByMessageKey('week_csv_url');
      if (!srcItem || !dateItem || !urlItem) return;

      function el(item) {
        // Clay items expose $element as a minified wrapper on some versions
        // and a bare node on others.
        var e = item.$element;
        return (e && e[0]) ? e[0] : e;
      }
      function applySource() {
        var useCsv = !!srcItem.get();
        var d = el(dateItem), u = el(urlItem);
        if (d) d.style.display = useCsv ? 'none' : '';
        if (u) u.style.display = useCsv ? '' : 'none';
      }
      srcItem.on('change', applySource);
      applySource();
    })();

    function applyPreviewState() {
      var shell = document.getElementById('mtprev-shell');
      if (!shell) return;

      var accentItem = clayConfig.getItemByMessageKey('accent_color');
      var themeItem  = clayConfig.getItemByMessageKey('theme_select');

      if (accentItem) {
        shell.style.setProperty('--acc', accentItem.get());
      }
      if (themeItem) {
        if (themeItem.get() === 'light') {
          shell.classList.add('mtprev-light');
        } else {
          shell.classList.remove('mtprev-light');
        }
      }
    }

    var accentItem = clayConfig.getItemByMessageKey('accent_color');
    var themeItem  = clayConfig.getItemByMessageKey('theme_select');

    // ─── Carry a pre-Pebble-64 accent across ──────────────────────────────────
    // Before this version the options were true Windows Phone hexes, which the
    // watch rounded down to its own 64-colour grid: #7E3878 arrived as #550055,
    // #825A2C as #AA5500. None of those old strings match an option any more, so
    // a <select> left alone would quietly drop back to the default and the user
    // would lose their colour the first time they opened settings.
    //
    // Applying the watch's own rounding (GColorFromRGBA truncates each channel
    // with >> 6) to the saved value lands it exactly on one of the new options,
    // because the new options ARE the grid. So the picker comes up showing the
    // colour the watch has been displaying all along.
    //
    // item.get() is no help here -- the select has already fallen back -- so the
    // raw value is read from Clay's own localStorage copy, the same place
    // index.js reads it from.
    function migrateAccent() {
      if (!accentItem) return;
      var raw;
      try {
        var st = JSON.parse(localStorage.getItem('clay-settings')) || {};
        raw = st[accentItem.messageKey] || st.accent_color;
      } catch (e) { return; }
      if (typeof raw !== 'string' || !/^#?[0-9a-f]{6}$/i.test(raw)) return;
      var have = '#' + raw.replace('#', '').toUpperCase();

      // The list is read off the element rather than repeated here, so it cannot
      // drift out of step with config.json.
      var el = accentItem.$element;
      var sel = el && (el[0] ? el[0].querySelector('select') : el.querySelector('select'));
      if (!sel) return;
      var opts = [];
      for (var o = 0; o < sel.options.length; o++) {
        var ov = sel.options[o].value;
        if (/^#[0-9a-f]{6}$/i.test(ov)) opts.push(ov.toUpperCase());
      }
      if (opts.indexOf(have) !== -1) return;   // offered as-is, nothing to do

      // Two separate reasons a saved value may not be offered, and both land here.
      //
      // It may be off-grid: before the Pebble-64 palette the options were true
      // Windows Phone hexes, which the watch rounded down with >> 6 per channel
      // (#7E3878 arrived as #550055). Applying that same rounding recovers the
      // colour the watch was actually showing.
      //
      // Or it may be exact but dropped: this release removes Cobalt #0055FF --
      // which was the default -- and Violet #AA00FF. Rounding does nothing for
      // those, so the nearest offered colour is the answer.
      //
      // Either way a <select> set to a value it has no option for renders as
      // nothing and silently resets the user to the default, so always land on
      // something real.
      var q = '#';
      for (var i = 1; i < 7; i += 2) {
        q += ('0' + (0x55 * (parseInt(have.substr(i, 2), 16) >> 6)).toString(16))
               .slice(-2).toUpperCase();
      }
      if (opts.indexOf(q) !== -1) { try { accentItem.set(q); } catch (e) {} return; }

      // Nearest offered. Plain RGB distance ties too often to be useful here --
      // Violet is equidistant from Indigo and Purple, Cobalt from Indigo and
      // Navy -- and breaks those ties by list order, which throws the hue away.
      // This is the "redmean" weighting, scaled by 256 to stay in integers; it
      // keeps Violet on Purple and Cobalt on Navy.
      function chan(hex, i) { return parseInt(hex.substr(i, 2), 16); }
      var best = null, bestD = Infinity;
      for (var k = 0; k < opts.length; k++) {
        var dR = chan(opts[k], 1) - chan(q, 1);
        var dG = chan(opts[k], 3) - chan(q, 3);
        var dB = chan(opts[k], 5) - chan(q, 5);
        var rbar = (chan(opts[k], 1) + chan(q, 1)) >> 1;
        var d = (512 + rbar) * dR * dR + 1024 * dG * dG + (767 - rbar) * dB * dB;
        if (d < bestD) { bestD = d; best = opts[k]; }
      }
      if (best) { try { accentItem.set(best); } catch (e) {} }
    }
    migrateAccent();

    if (accentItem) accentItem.on('change', applyPreviewState);
    if (themeItem)  themeItem.on('change', applyPreviewState);
    applyPreviewState();

    // ─── Hide heart rate on watches without the sensor ─────────────────────
    // Clay exposes the connected watch through clayConfig.meta. Basalt
    // (Pebble Time / Time Steel) has no optical HR sensor at all, so the
    // option is removed from the dropdowns rather than offered and then
    // showing "n/a" forever. Guarded: meta may be absent on older phone-app
    // versions, in which case the option simply stays listed.
    var watchInfo = clayConfig.meta && clayConfig.meta.activeWatchInfo;
    var platform  = watchInfo ? watchInfo.platform : null;
    // Every content type that needs the optical sensor: average, resting, and
    // the combined current/resting tile. Must stay in step with ContentId.
    var HRM_VALUES = ['5', '13', '14'];

    // ─── Configurable tiles: mirror the selectors into the preview ─────────
    // Sample values only -- the settings page has no access to live sensor
    // or weather data.
    var TILE_SLOTS = [
      { key:'tile_a_select', sfx:'a', dflt:0 },
      { key:'tile_b_select', sfx:'b', dflt:1 },
      { key:'tile_c_select', sfx:'c', dflt:2 },
      { key:'tile_d_select', sfx:'d', dflt:12 }
    ];

    function esc(s) {
      return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
    }

    // ─── Wind sample follows the Beaufort toggle ────────────────────────────
    // There is no wind-unit setting any more: the figure arrives from the
    // weather source already in whatever unit the Pebble app is set to, so the
    // page cannot know which one that is and the sample stays in km/h. The
    // Beaufort toggle is the one thing it CAN reproduce, and it converts from
    // m/s exactly as msToBeaufort() in index.js does -- which is why 12 km/h
    // reads as force 2 here and not the force 3 the old km/h table gave.
    var WIND_SAMPLE_KMH = 12;

    function windSample() {
      var it = clayConfig.getItemByMessageKey('wind_bft_toggle');
      if (it && it.get()) {
        var ms = WIND_SAMPLE_KMH / 3.6;
        var bounds = [0.5, 1.6, 3.4, 5.5, 8.0, 10.8, 13.9, 17.2, 20.8, 24.5, 28.5, 32.7];
        for (var b = 0; b < bounds.length; b++) {
          if (ms < bounds[b]) return b + ' bft';
        }
        return '12 bft';
      }
      return WIND_SAMPLE_KMH + ' km/h';
    }

    // ─── What the phone found installed ────────────────────────────────────
    // index.js puts the bitmask on clay.meta.userData just before it generates
    // this page's URL. It cannot come through localStorage: this page is a
    // webview on its own origin and shares nothing with the pkjs sandbox.
    //
    // `known` is false when enumeratePlugins() could not be consulted at all
    // (an older phone app, say). Hiding everything on that basis would be
    // worse than hiding nothing, so nothing is hidden.
    var userData  = (clayConfig.meta && clayConfig.meta.userData) || {};
    var avail     = parseInt(userData.avail, 10);
    var availKnown = userData.known === true && !isNaN(avail);
    if (isNaN(avail)) avail = 0;

    function haveSource(bit) { return !availKnown || (avail & bit) !== 0; }

    // ─── Plugin status boxes ────────────────────────────────────────────────
    // Always on screen, never hidden. A box that disappears once the plugin is
    // installed leaves you unable to tell "detected and working" apart from
    // "this page forgot to mention it" -- which is exactly the question you
    // ask when a tile is empty. Same three-state palette as AQI Monitor.
    var SB_BOX  = 'border-radius:6px;padding:10px 12px;margin:0 0 4px;' +
                  'font-size:14px;line-height:1.4;';
    var SB_BTN  = 'display:inline-block;margin-top:8px;padding:8px 14px;border-radius:6px;' +
                  'background:#ff4700;color:#fff;font-weight:bold;text-decoration:none;';
    var SB_OK   = 'background:#1f3d24;color:#9be7a8;';
    var SB_WARN = 'background:#4a3a14;color:#ffd98a;';
    var SB_FLAT = 'background:#333;color:#ccc;';

    function statusBox(tone, text, linkId, url, linkLabel) {
      var html = '<div style="' + SB_BOX + tone + '">&#9679; ' + text;
      if (linkId) {
        html += '<br><a style="' + SB_BTN + '" href="' + url + '" id="' + linkId + '">' +
                linkLabel + '</a>';
      }
      return html + '</div>';
    }

    // index.js reports a per-source state, because one availability bit cannot
    // tell "not installed" from "installed but not signed in".
    var srcStatus = userData.status || {};

    function pluginBox(slotId, state, installed, copy, linkId, url, label) {
      var el = document.getElementById(slotId);
      if (!el) return;
      var html;
      if (!availKnown) {
        html = statusBox(SB_FLAT, copy.unknown, linkId, url, label);
      } else if (state === 'auth') {
        html = statusBox(SB_WARN, copy.auth);
      } else if (state === 'error') {
        html = statusBox(SB_WARN, copy.error);
      } else if (installed) {
        html = statusBox(SB_OK, copy.ok);
      } else {
        html = statusBox(SB_FLAT, copy.missing, linkId, url, label);
      }
      el.innerHTML = html;
    }

    pluginBox('mt-om-status', srcStatus.air, !!(avail & AVAIL_AIR), {
      ok:      'OpenMeteo plugin detected. It supplies the air quality, UV/smog and pollen tiles.',
      auth:    'The OpenMeteo plugin needs attention &mdash; open its own settings page in the Pebble app.',
      error:   'The OpenMeteo plugin reported a problem. Check its permissions in the Pebble app.',
      missing: 'OpenMeteo plugin not found. The air quality, UV/smog and pollen tiles will stay empty without it.',
      unknown: 'Plugin status unknown yet. Open the watchface on your watch once, then come back here.'
    }, 'mt-om-link', 'https://apps.repebble.com/openmeteo_13d06d4a933e4bbab47c8756',
       'Get the OpenMeteo plugin');

    pluginBox('mt-cu-status', srcStatus.claude, !!(avail & AVAIL_CLAUDE), {
      ok:      'Claude Usage plugin detected and signed in.',
      auth:    'Claude Usage plugin found, but it is not signed in. Open its own settings page in the Pebble app and sign in with Claude.',
      error:   'The Claude Usage plugin reported a problem. Open its own settings page in the Pebble app.',
      missing: 'Claude Usage plugin not found. The Claude usage tile needs it.',
      unknown: 'Plugin status unknown yet. Open the watchface on your watch once, then come back here.'
    }, 'mt-cu-link', 'https://apps.repebble.com/61ec69843e964b6ea499df42',
       'Get the Claude Usage plugin');

    // Each button must go through Pebble.openUrl rather than being left as a
    // plain anchor. A bare <a> either navigates this webview away from the
    // settings page -- losing anything unsaved -- or is stopped by the page's
    // own url filter, which only allows the config host. openUrl recognises an
    // appstore link and opens the plugin's store page inside the Pebble app,
    // with no browser and no "wants to open..." prompt; anything else it would
    // hand to the browser after asking. The https form is used rather than
    // pebble://appstore/<id> because that scheme defaults to the REBBLE feed,
    // and both of these are on Pebble's.
    //
    // Wired AFTER the boxes are built, since the anchors only exist by then.
    ['mt-om-link', 'mt-cu-link'].forEach(function(id) {
      var a = document.getElementById(id);
      if (!a) return;                       // no button in this state
      var url = a.getAttribute('href');
      a.addEventListener('click', function(e) {
        e.preventDefault();
        if (window.Pebble && typeof Pebble.openUrl === 'function') {
          try {
            var r = Pebble.openUrl(url);
            // It answers with a promise; a rejection means the host declined,
            // and there is nothing useful to do about it but log.
            if (r && typeof r.catch === 'function') {
              r.catch(function(err) { console.log('openUrl failed: ' + err); });
            }
            return;
          } catch (err) { /* fall through to the old path */ }
        }
        // Older app versions have no bridge; a new tab at least keeps the
        // settings page intact.
        try { window.open(url, '_blank'); } catch (err2) {}
      });
    });

    // Drop options from a <select>, then make sure Clay agrees about what is
    // left selected.
    //
    // Removing the selected <option> makes the browser fall back to the first
    // remaining one on its own, so the VALUE is already right. What is not is
    // the label Clay shows beside the control: the select component refreshes
    // that only on a 'change' event, and calling item.set() would not raise
    // one, because its manipulator returns early when the value it is handed
    // already matches. Without the explicit trigger the control goes on
    // displaying the name of an option that no longer exists.
    function pruneSelect(item, shouldDrop) {
      if (!item || !item.$element) return;
      var root = item.$element[0] ? item.$element[0] : item.$element;
      var sel = root && root.querySelector ? root.querySelector('select') : null;
      if (!sel) return;

      var before = sel.value;
      var removed = false;
      for (var i = sel.options.length - 1; i >= 0; i--) {
        if (shouldDrop(sel.options[i].value)) { sel.remove(i); removed = true; }
      }
      if (!removed || !sel.options.length) return;
      if (sel.value !== before) {
        try { item.trigger('change'); } catch (e) {}
      }
    }

    // Found by label rather than by index: TILE_CONTENT is indexed by ContentId
    // and only ever appended to, but an index hard-coded here would still be a
    // second place to remember on the next append.
    function refreshWindSample() {
      for (var i = 0; i < TILE_CONTENT.length; i++) {
        if (TILE_CONTENT[i].t === 'WIND') { TILE_CONTENT[i].v = windSample(); return; }
      }
    }

    // The feels-like toggle drives the small weather tile's value and the
    // bracket on the wide one, so both have to be redrawn when it changes.
    function showFeels() {
      var it = clayConfig.getItemByMessageKey('feels_like_toggle');
      return it ? !!it.get() : true;
    }
    function refreshFeelsSample() {
      for (var i = 0; i < TILE_CONTENT.length; i++) {
        if (TILE_CONTENT[i].raw) {       // the small weather tile
          TILE_CONTENT[i].v = showFeels() ? '18° (16°)' : '18°C';
          return;
        }
      }
    }

    function renderFace(el, c) {
      if (!el) return;
      if (c.dual) {
        el.innerHTML =
          '<div class="mtprev-lbl mtprev-clip">' + esc(c.t) + '</div>' +
          '<div class="mtprev-t2row"><span class="mtprev-t2icon">' + esc(c.l1i) +
            '</span><span class="mtprev-t2val mtprev-clip">' + esc(c.l1v) + '</span></div>' +
          '<div class="mtprev-t2row"><span class="mtprev-t2icon">' + esc(c.l2i) +
            '</span><span class="mtprev-t2val mtprev-clip">' + esc(c.l2v) + '</span></div>';
      } else {
        el.innerHTML =
          '<div class="mtprev-lbl mtprev-clip' + (c.raw ? ' mtprev-lbl-raw' : '') + '">' +
            esc(c.t) + '</div>' +
          '<span class="mtprev-icon">' + esc(c.icon) + '</span>' +
          '<div class="mtprev-val mtprev-clip">' + esc(c.v) + '</div>';
      }
    }

    function applyTileSlot(slot) {
      refreshWindSample();
      refreshFeelsSample();
      var item = clayConfig.getItemByMessageKey(slot.key);
      var idx = item ? parseInt(item.get(), 10) : slot.dflt;
      if (isNaN(idx) || idx < 0 || idx >= TILE_CONTENT.length) idx = slot.dflt;
      renderFace(document.getElementById('mtprev-face-' + slot.sfx), TILE_CONTENT[idx]);
    }

    TILE_SLOTS.forEach(function(slot) {
      var item = clayConfig.getItemByMessageKey(slot.key);

      pruneSelect(item, function(value) {
        // No optical sensor on Basalt, and no tile for a source the phone
        // could not find.
        if (platform === 'basalt' && HRM_VALUES.indexOf(value) !== -1) return true;
        var need = TILE_NEEDS[value];
        return need !== undefined && !haveSource(need);
      });

      if (item) item.on('change', function() { applyTileSlot(slot); });
      applyTileSlot(slot);
    });

    // ─── The wide tile ──────────────────────────────────────────────────────
    function renderWide(which) {
      var el = document.getElementById('mtprev-face-wide');
      if (!el) return;
      el.className = 'mtprev-face mtprev-wide-' +
                     (which === 1 ? 'music' : which === 2 ? 'cal'
                      : which === 3 ? 'claude' : 'wthr');
      if (which === 3) {
        function gauge(cls, pct, left, right) {
          return '<div class="mtprev-cu-track ' + cls + '">' +
                   '<div class="mtprev-cu-fill" style="width:' +
                     Math.max(1, Math.round(pct * 1.18)) + 'px"></div></div>' +
                 '<div class="mtprev-cu-row"><span>' + left + '</span>' +
                   '<span>' + right + '</span></div>';
        }
        el.innerHTML =
          '<div class="mtprev-widetitle"><span class="mtprev-t2icon">t</span>' +
            '<span class="mtprev-lbl">Claude usage</span></div>' +
          gauge('mtprev-cu-g1', 47, '47%', '30/11@18') +
          gauge('mtprev-cu-g2', 72, '72%', '03/12@09');
      } else if (which === 1) {
        el.innerHTML =
          '<div class="mtprev-widetitle"><span class="mtprev-t2icon">s</span>' +
            '<span class="mtprev-lbl">Now playing</span></div>' +
          '<div class="mtprev-music-l1 mtprev-clip">Paranoid Android</div>' +
          '<div class="mtprev-music-l2 mtprev-clip">Radiohead</div>';
      } else if (which === 2) {
        el.innerHTML =
          '<div class="mtprev-widetitle"><span class="mtprev-t2icon">;</span>' +
            '<span class="mtprev-lbl">Next event</span></div>' +
          '<div class="mtprev-cal-times mtprev-clip">14:00-15:30</div>' +
          '<div class="mtprev-cal-desc">Quarterly review with the whole team</div>';
      } else {
        el.innerHTML =
          '<span class="mtprev-wthr-icon">c</span>' +
          '<div class="mtprev-wthr-temps">' +
            '<div class="mtprev-wthr-high">21°C' +
              (showFeels() ? '<span class="mtprev-wthr-feels"> (19°)</span>' : '') +
            '</div>' +
            '<div class="mtprev-wthr-low mtprev-clip">H 21°C L 14°C</div>' +
          '</div>';
      }
    }

    var wideItem = clayConfig.getItemByMessageKey('wide_slot_select');
    pruneSelect(wideItem, function(value) {
      var need = WIDE_NEEDS[value];
      return need !== undefined && !haveSource(need);
    });
    function applyWide() {
      var v = wideItem ? parseInt(wideItem.get(), 10) : 0;
      renderWide(isNaN(v) ? 0 : v);
    }
    if (wideItem) wideItem.on('change', applyWide);
    applyWide();

    // Toggling Beaufort rewrites the sample, so every slot has to be redrawn --
    // the wind tile may be sitting in any of the four, or in none.
    var windBftItem = clayConfig.getItemByMessageKey('wind_bft_toggle');
    if (windBftItem) {
      windBftItem.on('change', function() {
        TILE_SLOTS.forEach(function(slot) { applyTileSlot(slot); });
      });
    }

    // Feels-like reaches two tiles: the small weather one in any of the four
    // slots, and the bracket on the wide weather tile.
    var feelsItem = clayConfig.getItemByMessageKey('feels_like_toggle');
    if (feelsItem) {
      feelsItem.on('change', function() {
        TILE_SLOTS.forEach(function(slot) { applyTileSlot(slot); });
        applyWide();
      });
    }

    // Keep the clock ticking so the preview doesn't look frozen/dead.
    function tick() {
      var now = new Date();
      var timeEl = document.getElementById('mtprev-disp-time');
      var dayEl  = document.getElementById('mtprev-disp-day');
      var dateEl = document.getElementById('mtprev-disp-date');
      if (timeEl) {
        timeEl.textContent =
          now.getHours().toString().padStart(2, '0') + ':' +
          now.getMinutes().toString().padStart(2, '0');
      }
      if (dayEl) {
        var DAYS = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'];
        dayEl.textContent = DAYS[now.getDay()];
      }
      if (dateEl) {
        var dd = now.getDate().toString().padStart(2, '0');
        var mo = (now.getMonth() + 1).toString().padStart(2, '0');
        dateEl.textContent = dd + '/' + mo;
      }
    }
    tick();
    setInterval(tick, 15000);

    // ─── Translate the settings page text ────────────────────────────────────
    // Clay's config.json has no built-in per-item localization, so this
    // finds the two known English "text" blocks (and the Save button) by
    // their exact source content and swaps in a translated string if the
    // phone's language has one. navigator.language is the standard web API
    // for this — confirmed as the documented approach for phone language
    // detection in PebbleKit JS contexts. Falls back to leaving the
    // English default text in place for any unsupported language, since
    // that's already what's rendered before this runs.
    var phoneLang = ((navigator.language || 'en').split(/[-_]/)[0] || 'en').toLowerCase();
    var strings = CONFIG_I18N[phoneLang] || CONFIG_I18N.en;

    function replaceTextNode(oldText, newText) {
      if (!newText || oldText === newText) return;
      var walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT, null, false);
      var node;
      while ((node = walker.nextNode())) {
        if (node.textContent.trim() === oldText.trim()) {
          node.textContent = newText;
          return;
        }
      }
    }

    function setButtonLabel(oldLabel, newLabel) {
      if (!newLabel || oldLabel === newLabel) return;
      var candidates = document.querySelectorAll('button, input[type="submit"], input[type="button"]');
      for (var i = 0; i < candidates.length; i++) {
        var el = candidates[i];
        var current = (el.tagName === 'INPUT') ? el.value : el.textContent;
        if (current && current.trim() === oldLabel) {
          if (el.tagName === 'INPUT') {
            el.value = newLabel;
          } else {
            el.textContent = newLabel;
          }
          return;
        }
      }
    }

    if (phoneLang !== 'en') {
      replaceTextNode(CONFIG_I18N.en.dateOrderHelp, strings.dateOrderHelp);
      replaceTextNode(CONFIG_I18N.en.healthHelp, strings.healthHelp);
      setButtonLabel(CONFIG_I18N.en.save, strings.save);
    }
  });
};