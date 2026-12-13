# Accessibility Mod Manager

The mod is listed in the [Accessibility Mod Manager](https://github.com/RealAmethyst/AccessibilityModManager) through the catalog
[Lethal-Lawnmower/accessibility-mods](https://github.com/Lethal-Lawnmower/accessibility-mods): plugin `lethal-lawnmower`,
game `injustice-gods-among-us`. Test builds go to the `beta` channel.

One release has two packages. Windows gets the plain files. Linux gets a `proton` package, which also carries the bridge to
Orca and tells the manager how Steam has to start the game (`dinput8=n,b` and the folder for `WINEDLLPATH`), so nobody has to
type a launch option. Steam starts `DiscContentPCG/Injustice.exe` directly.

The settings file is not in these packages. The mod works without one and creates it when a setting is changed, so updates
leave a player's settings alone.

Injustice 2 is a second game in the catalog, `injustice-2`, with its own versions and tags such as `injustice2-v0.1.0`. `../injustice2/tools/make_release.py VERSION` makes the zip
for installing by hand and both folders for the manager; the rest is the same.

## New version

The tool is `amm-author` (0.31.0 from the manager's release v2.0.14). It and the catalog checkout live outside this repository.

1. `python3 tools/make_release.py VERSION`, then publish the GitHub release with that zip.
2. `python3 tools/stage_manager_packages.py OUT`
3. Build both packages from the catalog checkout:

   ```
   amm-author package build --source OUT/windows --game injustice-gods-among-us --version VERSION --target-platform windows --output OUT/injustice-gods-among-us-VERSION-windows.zip
   amm-author package build --source OUT/proton --game injustice-gods-among-us --version VERSION --target-platform proton --proton-config OUT/proton.json --output OUT/injustice-gods-among-us-VERSION-linux.zip
   ```
4. Add both to the GitHub release. `release publish` can only list one package, so write the release record by hand, with
   `linuxPackage` for the second one, and use `release add`, `index validate`, then `index publish`.

After unpacking the tool, `chmod +x amm-author tools/gh`: without the second one it reports "Couldn't verify whether ... is public".

Publishing needs the user's approval each time.

When `index publish` says the remote refused the push, the commit exists locally: check it, then `git -c credential.helper='!gh auth git-credential' push origin main` in the catalog checkout.
