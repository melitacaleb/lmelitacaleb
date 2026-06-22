# Motorist System - C++ / PostgreSQL rewrite

This is an object-oriented C++ rewrite of the original PHP app, server-rendering
the same Bootstrap-themed pages, talking to PostgreSQL (Neon) via libpqxx.
No PHP, no Apache - it's a single self-contained binary that listens on
`$PORT` directly, suitable for Render's Docker runtime.

## What's included in this slice

- **Auth**: admin login/logout, session-based (`AuthController`)
- **Dashboard**: stats cards + live search (`DashboardController`)
- **Motorists**: add / list (paginated + searchable) / view / edit / delete (`MotoristController`)
- **Motorbikes**: add, including the hire/owner sub-form (`MotorbikeController`)
- Shared infra: connection-pooled `Database`, `Session` (in-memory, cookie-based),
  `View` (inja templates), `PasswordHasher` (PBKDF2, replaces PHP's bcrypt),
  `Config` (env-var driven, parses `DATABASE_URL` the same way the PHP
  version did)

## What's NOT in this slice yet (next phase)

- The public `users/` area (registration, user dashboard, receipts, complaints)
- Admin reports/charts page, user communications/receipts issuing, complaints inbox
- `activity_log` writes (the table exists in the schema; nothing writes to it yet)

Say the word and I'll port these next using the same controller/model pattern.

## Architecture

```
src/
  core/         Config, Database (pool), Session, PasswordHasher, View, Http, AppContext
  models/       User, Motorist, Motorbike (+ HireDetail) - own their SQL
  controllers/  AuthController, DashboardController, MotoristController, MotorbikeController
  Router.hpp    maps URLs (kept as .php paths for structural parity) to controllers
  main.cpp      wires everything together, plus --create-admin CLI mode
views/          inja HTML templates, same Bootstrap theme/CSS as the PHP version
public/js/      app.js - the hire-section toggle + alert auto-dismiss, same as before
```

Each model owns its own SQL (e.g. `Motorist::list()`, `Motorbike::insertWithHire()`)
rather than controllers building queries inline - this is the OOP equivalent of
the old `executeQuery()`/`getRecordById()` helper functions, just scoped per-entity
instead of generic.

## Building locally

Requires: CMake 3.16+, a C++17 compiler, `libpq-dev`, `libpqxx-dev`, `libssl-dev`.
Everything else (cpp-httplib, nlohmann/json, inja) is fetched automatically by
CMake's `FetchContent` at configure time.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
cd build
DATABASE_URL="postgres://user:pass@localhost:5432/motorist_system" ./motorist_server
```

Then visit `http://localhost:8080/admin/login.php`.

## First-time setup: schema + admin user

```bash
psql "$DATABASE_URL" -f schema.postgres.sql

# from inside build/ (uses the same PasswordHasher the server verifies logins with)
./motorist_server --create-admin admin@example.com 'your-password' "System Administrator"
```

## Deploying to Render

1. Push this folder to a git repo (Dockerfile builds everything, including
   fetching dependencies - no separate build step needed on Render's side).
2. Render → New Web Service → Docker runtime → point at this repo.
3. Environment variables:
   - `DATABASE_URL` = your Neon connection string
   - `APP_ENV` = `production`
   - `SITE_NAME` = whatever you'd like displayed
4. Deploy, then exec into the running shell (or run a one-off job) to seed the
   admin user, OR temporarily add a startup step - the simplest option is
   running `--create-admin` from your own machine against the same
   `DATABASE_URL` before/after the first deploy, since Neon is reachable from
   anywhere with the connection string.

## Known caveats (read before relying on this in production)

- **Sessions are in-memory, single-process.** Fine for Render's default
  single instance. If you ever scale to multiple instances, sessions won't
  be shared between them - move session storage to Postgres or Redis first.
- **No CSRF protection yet** on the POST forms (the original PHP code had
  `generateCSRFToken()`/`verifyCSRFToken()` defined but never actually wired
  up either, so this isn't a regression - just flagging it as a gap worth
  closing before going live with real user data).
- **Docker image isn't multi-stage.** It includes the full build toolchain
  in the final image for now, trading image size for build reliability
  (exact runtime-only package names vary by Debian release and I can't
  test that locally). Can be slimmed down later if startup/storage cost on
  Render matters to you.
- **Email notifications** (used by complaints/receipts in the PHP version)
  aren't ported yet since that whole area isn't in this slice - when we get
  there, it'll need a real provider (Postmark/Resend/SendGrid) since this
  environment has no MTA either, same caveat as the PHP version.
