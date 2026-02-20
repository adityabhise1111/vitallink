// ============================================
// VITAL LINK - Hospital Vitals Dashboard
// ============================================
const express = require('express');
const path = require('path');

const app = express();
const PORT = process.env.PORT || 3000;

// View engine setup
app.set('view engine', 'ejs');
app.set('views', path.join(__dirname, 'views'));

// Serve static files
app.use(express.static(path.join(__dirname, 'public')));

// In-memory data storage
let latestVitals = {
    spo2: null,
    bpm: null,
    updatedAt: null
};

// Home route - Dashboard
app.get('/', (req, res) => {
    res.render('index', { vitals: latestVitals });
});

// API route - Receive data from ESP32
app.get('/api/vitals', (req, res) => {
    const { spo2, bpm } = req.query;
    const parsedSpo2 = parseFloat(spo2);
    const parsedBpm = parseFloat(bpm);

    latestVitals = {
        spo2: isNaN(parsedSpo2) ? latestVitals.spo2 : parsedSpo2,
        bpm: isNaN(parsedBpm) ? latestVitals.bpm : parsedBpm,
        updatedAt: new Date().toLocaleString()
    };

    console.log('Received vitals:', latestVitals);
    res.json({ status: 'success' });
});

// Test route - Generate random vitals data
app.get('/test', (req, res) => {
    // Generate random SpO2 (94-100) and BPM (60-100)
    const randomSpo2 = Math.floor(Math.random() * 7) + 94;
    const randomBpm = Math.floor(Math.random() * 41) + 60;

    latestVitals = {
        spo2: randomSpo2,
        bpm: randomBpm,
        updatedAt: new Date().toLocaleString()
    };

    console.log('Test vitals:', latestVitals);
    res.json({ status: 'success', vitals: latestVitals });
});

// Start server
app.listen(PORT, () => {
    console.log('VITAL LINK running on port ' + PORT);
    console.log('Dashboard: http://localhost:' + PORT);
});
