# Working on NX Translate

This is a private development project. Read the [private development license](LICENSE) and confirm agreement with the owner before receiving access. Work on a branch of the official repository. Keep clones local. Do not fork the project.

## Submit a change

1. Clone the private repository using your own GitHub account. Use the existing checkout if you have one.
2. Start a focused branch from current `main`, for example `git switch -c feature/catalog-filter`.
3. Add a regression test with synthetic data. Follow the [build and test instructions](README.md#build-and-test). Note which checks used a real console.
4. Push that branch to `origin` and open a pull request against `main` in the same repository. Check the files and commit metadata before pushing.
5. The maintainer reviews changes before merging. Treat this as a team convention unless enforcement has been configured.

## What stays off GitHub

Keep translation ZIPs, permission correspondence, game files, console reports and screenshots with personal information outside the repository. This includes issues, pull requests, logs and build artifacts. Never commit API keys, private signing seeds or pairing codes. For shared examples, use synthetic files and placeholders.

Catalog entries require attribution and a source link. Follow [the publisher guide](KATALOG-PL.md) before enabling a direct download. A contributor's code license does not cover game content or third-party translations.

## Maintainer checklist

- Keep the repository private. Check access, outstanding invitations and the fork policy before adding anyone. To enforce a disabled fork setting on GitHub, use an organization-owned private repository with forking turned off.
- Record each collaborator's agreement privately before granting access. Review and revoke access when work ends.
- Before a public release, review contribution permissions and dependency notices. Keep the source repository private if GitHub forks must remain unavailable. Prepare public binaries and user terms separately.
