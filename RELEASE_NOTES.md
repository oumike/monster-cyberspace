### Monster for Cyberspace (next release)

### Changes

- Unread: **Mark all read** now clears everything, however many notifications are waiting. Cyberspace marks up to 5,000 per request, so the device keeps asking (at most 10 times) while the server says more are left.
- Releases: CI now fails a build when any board's firmware gets within 1 MiB of filling its app slot, and release images are signed only from `main`.
