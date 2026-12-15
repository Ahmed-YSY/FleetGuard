const { startTestServer } = require('./helpers/server-process');

describe('static files and login', () => {
    let server;

    beforeAll(async () => {
        server = await startTestServer({ DASHBOARD_PASSWORD: 'test-password', SESSION_SECRET: 'test-secret' });
    }, 30000);

    afterAll(async () => {
        if (server) await server.stop();
    });

    const login = (password) =>
        fetch(`${server.baseUrl}/api/login`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ password }),
        });

    test.each(['/server.js', '/package.json', '/.env.example', '/database/schema.sql'])(
        'does not serve %s',
        async (file) => {
            const res = await fetch(server.baseUrl + file);
            expect(res.status).toBe(404);
        }
    );

    test('rejects API requests without a session', async () => {
        const res = await fetch(`${server.baseUrl}/api/devices`);
        expect(res.status).toBe(401);
    });

    test('sends the dashboard page back to the login', async () => {
        const res = await fetch(`${server.baseUrl}/index.html`, { redirect: 'manual' });
        expect(res.status).toBe(302);
        expect(res.headers.get('location')).toBe('/login.html?expired=1');
    });

    test('does not tell the MQTT topic before login', async () => {
        const res = await fetch(`${server.baseUrl}/config.js`);
        expect(await res.text()).not.toContain('telemetry');
    });

    test('rejects a wrong password', async () => {
        const res = await login('wrong');
        expect(res.status).toBe(401);
        expect(res.headers.get('set-cookie')).toBeNull();
    });

    test('accepts the password and opens the API', async () => {
        const res = await login('test-password');
        expect(res.status).toBe(200);

        const cookie = res.headers.get('set-cookie').split(';')[0];
        const devices = await fetch(`${server.baseUrl}/api/devices`, { headers: { Cookie: cookie } });
        expect(devices.status).toBe(200);

        const config = await fetch(`${server.baseUrl}/config.js`, { headers: { Cookie: cookie } });
        expect(await config.text()).toContain('fleetguard/device01/telemetry');
    });

    test('rejects a session with a changed expiry date', async () => {
        const res = await login('test-password');
        const signature = res.headers.get('set-cookie').split(';')[0].split('.')[1];
        const forged = `dashboard_session=${Date.now() + 1e12}.${signature}`;
        const devices = await fetch(`${server.baseUrl}/api/devices`, { headers: { Cookie: forged } });
        expect(devices.status).toBe(401);
    });
});
