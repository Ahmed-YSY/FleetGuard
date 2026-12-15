# Security

Only the latest version on `main` gets fixes.

## Report a problem

Please don't describe the problem in a public issue. Open an issue with the title "Security
contact" and no details, and I will reply with a private way to send them. Please give me a
reasonable time to fix it before you publish anything.

Test only on your own devices and servers. Don't read or change the data of other people on the
public MQTT broker.

## Known limits

- The firmware sends MQTT without TLS.
- The default MQTT broker is public. Anyone who knows the topic can read the messages.
- ESP-NOW frames between the OBD-II node and the tracker are not encrypted.
- The dashboard has one shared password and no user accounts. Run it behind HTTPS.
- Gemini and Telegram keys are stored in the browser.
