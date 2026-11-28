# Contributing to MaxxClipper

Open an issue with the behavior you observed and the change you propose. Keep pull requests focused, and include the checks you ran and their results.

The Python reference tools in `Tools/` require NumPy and SciPy. Install Matplotlib as well to generate the transfer-curve plot. Run the tools from the repository root:

```sh
python3 Tools/measure_softclassic_aliasing.py
python3 Tools/compare_clip_curves.py
```

For audio reports, include the input level, sample rate, clip settings, and oversampling factor so others can repeat the test.

## First release checklist

- Verify that `main` passes the macOS and Windows CI jobs, including DSP tests and pluginval.
- Review the `0.1.0` changelog and set its release date.
- Set the CMake project version to `0.1.0` and verify that it matches `v0.1.0`.
- Obtain the repository owner's confirmation before creating or pushing any tag.
- Create the annotated tag with `git tag -a v0.1.0 -m "Release v0.1.0"`, then push it with `git push origin v0.1.0`.
- Verify that the GitHub Release has the changelog notes, both platform archives, the Windows setup executable, and `SHA256SUMS.txt`.
- Download the assets on clean macOS and Windows machines, verify the checksums, and load each supported format in a host.

### Optional macOS signing

In GitHub, open **Settings → Secrets and variables → Actions → New repository secret**. Add the following repository secrets to enable Developer ID signing and notarization.

| Secret | Value |
|---|---|
| `APPLE_CERT_P12` | Base64-encoded Developer ID Application certificate export with private key |
| `APPLE_CERT_PASSWORD` | Password for that PKCS#12 export |
| `APPLE_ID` | Apple Account email for notarization |
| `APPLE_TEAM_ID` | Apple Developer team ID |
| `APPLE_APP_PASSWORD` | Apple app-specific password |

When a signing secret is absent, the workflow produces an unsigned archive and marks it in the release notes. If publishing fails because the repository disallows its workflow token from writing releases, check **Settings → Actions → General → Workflow permissions** with the repository administrator. The publish job alone requests `contents: write`.
