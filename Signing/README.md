# House of Mice port: public APK signing key

Every Android build of the port is signed with this key, and the key is published on purpose, so community and modded builds
can update an installed copy without an uninstall (an uninstall deletes the Android save).

- File: `house-of-mice-port.keystore` (PKCS12), alias `houseofmiceport`, store and key password `houseofmiceport`
- Certificate: `CN=House of Mice Port` (no personal details), RSA 2048, valid 2026-12-02 .. 2054-04-19
- SHA-256 fingerprint: `7F:6B:01:95:4C:17:B8:52:67:5B:E0:08:C1:81:29:E0:24:8C:C0:51:DA:B8:75:43:D4:77:92:84:C0:C4:9A:F5`
- Used by `Port/HouseOfMice/proj.android/app/build.gradle` (release signing config; `-PKEY_STORE_FILE=...` with
  `KEY_STORE_PASSWORD`, `KEY_ALIAS` and `KEY_PASSWORD` signs with another key instead).
- Consequence of a public key: anyone can sign an APK that installs as an update to this one. "Official" means the APK from the
  project's release page, not the signature. Never reuse this key for another app.
