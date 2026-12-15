// Publishes made-up tracker messages, so the dashboard can be tried without
// hardware. The route runs from Monas down Jl. Sudirman in Jakarta and back.
//
//   npm run simulate              normal driving
//   npm run simulate -- --events  also opens a door and reports a fuel theft

require('dotenv').config();
const mqtt = require('mqtt');

const BROKER = process.env.MQTT_BROKER_URL || 'mqtt://broker.hivemq.com:1883';
const TOPIC = process.env.MQTT_TOPIC || 'fleetguard/device01/telemetry';
const WITH_EVENTS = process.argv.includes('--events');
const INTERVAL_MS = 2000;
const STEP_M = 25;

// Road geometry (c) OpenStreetMap contributors
// prettier-ignore
const ROUTE = [
    [-6.178998, 106.822979], [-6.179723, 106.82298], [-6.180423, 106.823104], [-6.180623, 106.823185],
    [-6.180766, 106.823157], [-6.180894, 106.823052], [-6.181133, 106.823028], [-6.185221, 106.82328],
    [-6.190775, 106.823057], [-6.194073, 106.823141], [-6.194254, 106.8232], [-6.194763, 106.823523],
    [-6.194981, 106.823569], [-6.195241, 106.823497], [-6.19549, 106.823267], [-6.195684, 106.823191],
    [-6.199432, 106.823288], [-6.200888, 106.823252], [-6.204298, 106.822536], [-6.207635, 106.822156],
    [-6.208145, 106.822071], [-6.208813, 106.821903], [-6.209737, 106.821554], [-6.212522, 106.820137],
    [-6.213199, 106.819736], [-6.213902, 106.819202], [-6.214401, 106.818751], [-6.214813, 106.818495],
    [-6.215004, 106.818271], [-6.215234, 106.817871], [-6.222233, 106.809027], [-6.224008, 106.806322],
    [-6.225259, 106.804626], [-6.228301, 106.80063], [-6.228884, 106.799944], [-6.228958, 106.799886],
    [-6.229184, 106.799812], [-6.229019, 106.799764], [-6.22887, 106.79977], [-6.228617, 106.799919],
    [-6.227848, 106.80082], [-6.224219, 106.805605], [-6.222515, 106.808234], [-6.22201, 106.808951],
    [-6.221308, 106.809797], [-6.219545, 106.812123], [-6.214863, 106.817951], [-6.214615, 106.818138],
    [-6.214119, 106.818734], [-6.21315, 106.819476], [-6.212822, 106.819687], [-6.212149, 106.820077],
    [-6.210074, 106.821122], [-6.209402, 106.821446], [-6.208789, 106.82167], [-6.207721, 106.821919],
    [-6.204235, 106.82232], [-6.201713, 106.82288], [-6.200571, 106.823065], [-6.199688, 106.823075],
    [-6.195757, 106.822979], [-6.195644, 106.822946], [-6.195278, 106.822605], [-6.195159, 106.822543],
    [-6.19493, 106.822513], [-6.194707, 106.822585], [-6.194317, 106.822922], [-6.194195, 106.822935],
    [-6.190518, 106.822859], [-6.188965, 106.822865], [-6.186181, 106.823004], [-6.185225, 106.823009],
    [-6.184615, 106.822935], [-6.183281, 106.822893], [-6.180931, 106.822743], [-6.180858, 106.822634],
    [-6.180667, 106.822544], [-6.180462, 106.822594], [-6.180047, 106.822621], [-6.174613, 106.822759],
    [-6.174494, 106.822809], [-6.174452, 106.822908], [-6.174479, 106.823006], [-6.174627, 106.82309],
];
const METRES_PER_DEGREE = 111320;

let seq = 0;
let step = 0;
let fuel = 72;

function position() {
    let left = step * STEP_M;
    for (;;) {
        for (let i = 0; i < ROUTE.length; i++) {
            const [aLat, aLng] = ROUTE[i];
            const [bLat, bLng] = ROUTE[(i + 1) % ROUTE.length];
            const length = Math.hypot(bLat - aLat, bLng - aLng) * METRES_PER_DEGREE;
            if (left <= length) {
                const r = left / length;
                return [aLat + (bLat - aLat) * r, aLng + (bLng - aLng) * r];
            }
            left -= length;
        }
    }
}

function message() {
    step++;
    const [lat, lng] = position();
    const speed = 42 + 8 * Math.sin(step / 6);
    const doorOpen = WITH_EVENTS && step % 40 >= 15 && step % 40 < 20;
    const theft = WITH_EVENTS && step % 40 === 30;
    fuel -= theft ? 12 : 0.01;
    if (fuel < 20) fuel = 72;

    const common = {
        seq: ++seq,
        ts_ms: Math.round(process.uptime() * 1000),
        device_id: 'fleetguard-sim',
        utc: new Date().toISOString().slice(0, 19) + 'Z',
        s1: 1,
        s2: 1,
        mag1: doorOpen ? 0 : 1,
        mag2: 1,
        loc: 1,
        lat: Number(lat.toFixed(6)),
        lng: Number(lng.toFixed(6)),
        type: 'live',
    };
    if (theft) {
        return {
            ...common,
            event: 'fuel_theft',
            reason: 'sensor_drop',
            fuel_sensor: { pct: fuel, from_pct: fuel + 12, drop_pct: 12, liters: fuel * 2, stolen_l: 24 },
            type: 'alarm',
        };
    }
    return {
        ...common,
        event: doorOpen ? 'sensor_alert' : 'obd2',
        gps_fix: true,
        gps_has_fix: true,
        gps_has_stored: false,
        gps_age_ms: 800,
        gps_speed: Number((speed + 0.6).toFixed(1)),
        alt: 12,
        theft_detected: false,
        obd: {
            speed: Number(speed.toFixed(1)),
            rpm: Math.round(900 + speed * 34),
            throttle: Math.round(18 + 6 * Math.sin(step / 6)),
            coolant_temp: 88,
            engine_load: Math.round(34 + 8 * Math.sin(step / 5)),
            fuel_level: Number(fuel.toFixed(1)),
            fuel_theft: false,
        },
        alarms: { speed: false, rpm: false, coolant: false, engine_load: false, throttle: false, fuel_theft: false },
    };
}

const client = mqtt.connect(BROKER);
client.on('connect', () => {
    console.log(`Sending simulated data to ${TOPIC}. Press Ctrl+C to stop.`);
    setInterval(() => {
        const data = message();
        client.publish(TOPIC, JSON.stringify(data));
        console.log(`#${data.seq} ${data.event} ${data.lat}, ${data.lng}`);
    }, INTERVAL_MS);
});
client.on('error', (err) => {
    console.error('MQTT error:', err.message);
    process.exit(1);
});
