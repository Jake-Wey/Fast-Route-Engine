const API_BASE = 'http://localhost:8080';

let map;
let routeLayer;
let markersLayer;

document.addEventListener('DOMContentLoaded', () => {
    initMap();
    loadStats();
    setupEventListeners();
})

function initMap() {
    map = L.map('map').setView([37.7749, -122.4194], 12);

    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
        attribution: '© OpenStreetMap contributors',
        maxZoom: 19
    }).addTo(map);

    routeLayer = L.layerGroup().addTo(map);
    markersLayer = L.layerGroup().addTo(map);

    map.on('click', onMapClick);
}

async function loadStats() {
    try {
        const response = await fetch(`${API_BASE}/stats`);
        const data = await response.json();

        document.getElementById('node-count').textContent = 
            data.nodes.toLocaleString();
        document.getElementById('edge-count').textContent =
            data.edges.toLocaleString();
    } catch (error) {
        console.error('Failed to load stats:', error);
    }
}

function setupEventListeners() {
    document.getElementById('route-btn').addEventListener('click', findRoute);
    document.getElementById('clear-btn').addEventListener('click', clearAll);
}

function onMapClick(e) {
    const lat = e.latlng.lat.toFixed(6);
    const lon = e.latlng.lng.toFixed(6);

    const srcLat = document.getElementById('src-lat');
    const srcLon = document.getElementById('src-lon');
    const dstLat = document.getElementById('dst-lat');
    const dstLon = document.getElementById('dst-lon');

    if (!srcLat.value || !srcLon.value) {
        srcLat.value = lat;
        srcLon.value = lon;
        addMarker(lat, lon, 'start', 'Start');
    } else if (!dstLat.value || !dstLon.value) {
        dstLat.value = lat;
        dstLon.value = lon;
        addMarker(lat, lon, 'end', 'Destination');
    }
}

function addMarker(lat, lon, type, label) {
    const color = type === 'start' ? '#00ff88' : '#ff4444';

    const marker = L.circleMarker([lat, lon], {
        radius: 10,
        fillColor: color,
        color: '#fff',
        weight: 2,
        opacity: 1,
        fillOpacity: 1
    }).addTo(markersLayer);

    marker.bindTooltip(label, { permanent: false });
}

async function findRoute() {
    const srcLat = document.getElementById('src-lat').value;
    const srcLon = document.getElementById('src-lon').value;
    const dstLat = document.getElementById('dst-lat').value;
    const dstLon = document.getElementById('dst-lon').value;

    if (!srcLat || !srcLon || !dstLat || !dstLon) {
        alert('Please enter both source and destination coordinates');
        return;
    }

    const startTime = performance.now();

    try {
        const response = await fetch(
            `${API_BASE}/route?src=${srcLat},${srcLon}&dst=${dstLat},${dstLon}`
        );

        const endTime = performance.now();
        const queryTime = (endTime - startTime).toFixed(2);

        if (!response.ok) {
            throw new Error('Route not found');
        }

        const data = await response.json();
        displayResult(data, queryTime);
        drawRoute(data.geojson);
    } catch (error) {
        alert('Error: ' + error.message);
        console.error(error);
    }
}

function clearAll() {
    document.getElementById('src-lat').value = '';
    document.getElementById('src-lon').value = '';
    document.getElementById('dst-lat').value = '';
    document.getElementById('dst-lon').value = '';

    document.getElementById('result-panel').classList.add('hidden');

    routeLayer.clearLayers();
    markersLayer.clearLayers();
}

function displayResult(data, queryTime) {
    const panel = document.getElementById('result-panel');
    panel.classList.remove('hidden');

    document.getElementById('distance').textContent = 
        (data.distance_km || 0).toFixed(2) + 'km';

    const timeSeconds = data.time_seconds || 0;
    const minutes = Math.floor(timeSeconds / 60);
    const seconds = Math.floor(timeSeconds % 60);
    document.getElementById('time').textContent = `${minutes}m ${seconds}s`;

    document.getElementById('query-time').textContent = queryTime + ' ms';
}

function drawRoute(geojson) {
    routeLayer.clearLayers();

    if (!geojson) return;

    const routeStyle = {
        color: '#00d4ff',
        weight: 5,
        opacity: 0.8
    };

    const route = L.geoJSON(geojson, {
        style: routeLayer
    }).addTo(routeLayer);

    map.fitBounds(route.getBounds(), {padding: [50, 50]});
}
