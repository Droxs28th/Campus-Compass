// Campus Compass front end: talks to the JSON API in src/server.cpp and
// draws results on a Leaflet map.

const CAMPUS_CENTER = [41.8718, -87.6513];
const ROUTE_COLORS = ['#1f6feb', '#d9480f'];

const map = L.map('map').setView(CAMPUS_CENTER, 17);
L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png', {
  maxZoom: 19,
  attribution: '&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors',
}).addTo(map);

const overlay = L.layerGroup().addTo(map);
const inputA = document.getElementById('building-a');
const inputB = document.getElementById('building-b');
const result = document.getElementById('result');
let mode = 'route';
let selectedInput = inputA;

// --- helpers ---------------------------------------------------------------

async function api(path, params) {
  const response = await fetch(`${path}?${new URLSearchParams(params)}`);
  const body = await response.json();
  if (!response.ok) throw new Error(body.error || 'Request failed');
  return body;
}

function escapeHtml(text) {
  const div = document.createElement('div');
  div.textContent = text;
  return div.innerHTML;
}

function showError(message) {
  result.innerHTML = `<p class="error">${escapeHtml(message)}</p>`;
}

function addMarker(building, label) {
  L.marker([building.lat, building.lon])
    .bindPopup(`<b>${escapeHtml(label)}</b><br>${escapeHtml(building.name)}`)
    .addTo(overlay);
}

function drawRoute(route, color) {
  return L.polyline(route.points, { color, weight: 5, opacity: 0.8 }).addTo(overlay);
}

function selectInput(input) {
  selectedInput = input;
  inputA.classList.toggle('selected', input === inputA);
  inputB.classList.toggle('selected', input === inputB);
}

// --- modes -----------------------------------------------------------------

function setMode(newMode) {
  mode = newMode;
  document.querySelectorAll('.tab').forEach((tab) => {
    tab.classList.toggle('active', tab.dataset.mode === mode);
  });
  const meeting = mode === 'meet';
  document.getElementById('label-a').textContent = meeting ? 'Person 1' : 'From';
  document.getElementById('label-b').textContent = meeting ? 'Person 2' : 'To';
  document.querySelector('.go').textContent = meeting ? 'Find meeting point' : 'Find route';
  overlay.clearLayers();
  result.innerHTML = '';
}

async function findRoute() {
  const data = await api('/api/route', { from: inputA.value, to: inputB.value });
  const line = drawRoute(data, ROUTE_COLORS[0]);
  addMarker(data.from, 'Start');
  addMarker(data.to, 'End');
  map.fitBounds(line.getBounds(), { padding: [40, 40] });
  result.innerHTML =
    `<p><b>${escapeHtml(data.from.name)}</b> to <b>${escapeHtml(data.to.name)}</b>: ` +
    `${data.miles.toFixed(2)} miles (about ${Math.round(data.miles * 20)} min walk).</p>`;
}

async function findMeetingPoint() {
  const data = await api('/api/meet', { a: inputA.value, b: inputB.value });
  const bounds = L.latLngBounds([]);
  data.routes.forEach((route, i) => bounds.extend(drawRoute(route, ROUTE_COLORS[i]).getBounds()));
  addMarker(data.a, 'Person 1');
  addMarker(data.b, 'Person 2');
  addMarker(data.meet, 'Meet here');
  map.fitBounds(bounds, { padding: [40, 40] });
  result.innerHTML =
    `<p>Meet at <b>${escapeHtml(data.meet.name)}</b>.</p>` +
    [data.a, data.b].map((person, i) =>
      `<p><span class="swatch" style="background:${ROUTE_COLORS[i]}"></span>` +
      `From ${escapeHtml(person.name)}: ${data.routes[i].miles.toFixed(2)} miles</p>`).join('');
}

// --- events ----------------------------------------------------------------

document.querySelectorAll('.tab').forEach((tab) => {
  tab.addEventListener('click', () => setMode(tab.dataset.mode));
});

[inputA, inputB].forEach((input) => {
  input.addEventListener('focus', () => selectInput(input));
  // Refresh the suggestion list as the user types.
  input.addEventListener('input', async () => {
    try {
      const matches = await api('/api/buildings', { q: input.value, limit: 15 });
      document.getElementById('building-names').innerHTML = matches
        .map((b) => `<option value="${escapeHtml(b.name)}">`).join('');
    } catch (_) { /* suggestions are optional */ }
  });
});

document.getElementById('query').addEventListener('submit', async (event) => {
  event.preventDefault();
  overlay.clearLayers();
  try {
    if (mode === 'meet') await findMeetingPoint();
    else await findRoute();
  } catch (err) {
    showError(err.message);
  }
});

// Clicking the map fills the selected box with the nearest building.
map.on('click', async (event) => {
  try {
    const b = await api('/api/nearest', { lat: event.latlng.lat, lon: event.latlng.lng });
    selectedInput.value = b.name;
    L.popup().setLatLng([b.lat, b.lon]).setContent(escapeHtml(b.name)).openOn(map);
    selectInput(selectedInput === inputA ? inputB : inputA);
  } catch (err) {
    showError(err.message);
  }
});

selectInput(inputA);
