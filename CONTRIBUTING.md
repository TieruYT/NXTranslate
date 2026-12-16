# Working on NX Translate

Read the [NX Translate Community License v1.0](LICENSE) before contributing. You can develop changes in a GitHub fork and submit them for review. You keep your copyright and grant TieruYT permission to adapt and publish your contribution in the official project under section 5. Separate distribution of the program is restricted under section 4.

## Submit a change

1. Fork [TieruYT/NXTranslate](https://github.com/TieruYT/NXTranslate) on GitHub and clone your fork. Collaborators with write access may use a branch in the official repository.
2. Start a focused branch from current `main`, for example `git switch -c feature/catalog-filter`.
3. Add a regression test with synthetic data where applicable. Follow the [build and test instructions](README.en.md#build--test). Note which checks used a real console.
4. Push the branch to your fork and open a pull request against `TieruYT/NXTranslate:main`. Describe the change and confirm the contribution terms in the PR template. Identify any third-party code and its license.
5. The maintainer reviews changes before merging. Treat this as a team convention unless enforcement has been configured.

## What stays off GitHub

Keep translation ZIPs, permission correspondence, game files, console reports and screenshots with personal information outside the repository. This includes issues, pull requests, logs and build artifacts. Never commit API keys, private signing seeds or pairing codes. For shared examples, use synthetic files and placeholders.

Catalog entries require attribution and a source link. Follow [the publisher guide](KATALOG-PL.md) before enabling a direct download. A contributor's code license does not cover game content or third-party translations.

## Maintainer checklist

- Check the contributor's confirmation, the license version and any third-party notices before merging. Keep the pull request as a record.
- Check permissions separately for any earlier private contributions before public distribution.
- Link the license for the released revision in the release notes and preserve third-party notices.
