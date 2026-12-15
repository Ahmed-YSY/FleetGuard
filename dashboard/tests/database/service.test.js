const { loadDatabaseStack } = require('../helpers/browser-db-harness');

describe('database/service.js', () => {
    let SGUDAL;
    let SGUService;

    beforeAll(async () => {
        ({ SGUDAL, SGUService } = await loadDatabaseStack());
        await SGUService.init({ autoMigrate: false });
    });

    test('stores the first message of an unknown device', () => {
        SGUService.Telemetry.store('fleetguard-01', {
            event: 'obd2',
            lat: -6.1754,
            lng: 106.8272,
            gps_speed: 43.5,
            alt: 12,
            loc: 1,
            s1: 1,
            s2: 1,
            mag1: 1,
            mag2: 1,
            obd: { speed: 42, rpm: 1800, fuel_level: 71.5, fuel_theft: false },
            type: 'live',
        });

        const row = SGUDAL.Telemetry.getLatest('fleetguard-01');
        expect(row.speed).toBe(43.5);
        expect(row.fuel_level).toBe(71.5);
        expect(row.fuel_cap_open).toBe(0);
        expect(row.fuel_theft_detected).toBe(0);
        expect(row.satellites).toBeNull();
    });

    test('marks a fuel theft and keeps the time of a buffered record', () => {
        SGUService.Telemetry.store('fleetguard-02', {
            event: 'fuel_theft',
            utc: '2026-01-02T03:04:05Z',
            s2: 0,
            fuel_sensor: { pct: 40 },
            type: 'buffered',
        });

        const row = SGUDAL.Telemetry.getLatest('fleetguard-02');
        expect(row.timestamp).toBe('2026-01-02T03:04:05Z');
        expect(row.fuel_level).toBe(40);
        expect(row.fuel_cap_open).toBe(1);
        expect(row.fuel_theft_detected).toBe(1);
    });

    test('logs an event once, also before any device is known', () => {
        SGUService.Events.log('WARNING', 'Door 1 Opened', 'test', 0, { device_id: 'never-seen' });

        const rows = SGUDAL.Events.getAll().filter((e) => e.event === 'Door 1 Opened');
        expect(rows).toHaveLength(1);
        expect(rows[0].device_id).toBeNull();
    });
});
