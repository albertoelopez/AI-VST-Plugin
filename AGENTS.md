# Repository Guidelines

## Project Structure & Module Organization
This repository is a Turborepo monorepo for an AI music plugin stack.
- `apps/ui`: React + Vite frontend (`src/`, unit tests in `tests/unit`, Playwright specs in `tests/e2e`).
- `packages/*`: Shared TypeScript libraries (`api-client`, `audio-utils`, `types`, `ui-components`).
- `services/api`: Fastify TypeScript API gateway.
- `services/inference`: FastAPI Python inference service.
- `plugin`: JUCE/C++ VST3/AU/Standalone plugin (`Source/`, build via CMake).
- `.github/workflows/ci.yml`: CI checks and required pipelines.

## Build, Test, and Development Commands
Use Node `>=20` (CI uses Node 20).
- `npm ci`: Install workspace dependencies.
- `npm run dev`: Run all dev tasks through Turbo.
- `npm run build`: Build all workspaces.
- `npm run lint`: Run ESLint across packages.
- `npm run typecheck`: Run TypeScript checks.
- `npm run test:unit`: Run Jest unit tests.
- `npm run test:e2e`: Run Playwright end-to-end tests.
- `npm run test:coverage`: Generate coverage reports.
- `npm run plugin:build` or `npm run plugin:build:debug`: Build JUCE plugin artifacts.

## Coding Style & Naming Conventions
- TypeScript/JavaScript formatting is controlled by Prettier (`.prettierrc`): 2 spaces, single quotes, no semicolons, trailing commas (`es5`), print width 100.
- Linting uses ESLint + `@typescript-eslint`; avoid unused vars (prefix intentional args with `_`).
- Prefer `PascalCase` for React components (`Button.tsx`), `camelCase` for functions/variables, and `*.test.ts`/`*.test.tsx` for unit tests.

## Testing Guidelines
- Frameworks: Jest (unit), Playwright (e2e).
- Global coverage target is enforced at root Jest config: 75% branches, 80% functions/lines/statements.
- Place tests beside source or in app test folders, following existing naming: `App.test.tsx`, `app.spec.ts`.
- Run locally before PR: `npm run lint && npm run typecheck && npm run test:unit && npm run test:e2e`.

## Commit & Pull Request Guidelines
Git history uses short, imperative subjects (examples: `Add ...`, `Modernize ...`, `Initial commit ...`).
- Keep commit messages concise, present-tense, and scoped.
- PRs should include: purpose, changed modules (for example `apps/ui`, `plugin/Source`), test evidence, and screenshots/GIFs for UI/plugin visual changes.
- Link related issues and call out any follow-up work or known limitations.
