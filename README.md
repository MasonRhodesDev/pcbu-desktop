# PC Bio Unlock

> [!NOTE]
> Fork changes in this branch focus on Linux multi-interface reliability:
> - Linux `Auto detect` no longer relies on a stale saved MAC as the primary interface choice.
> - Linux route discovery now captures gateway/default-route information for saner interface ranking.
> - UDP unlock broadcasts can bind to **all eligible interfaces** instead of a single guessed IP.
> - A Linux setting is added to choose between binding UDP unlock traffic to **all** interfaces or only **selected** interfaces.

This is the desktop app for PC Bio Unlock.  
Get the mobile app:

<a href="https://play.google.com/store/apps/details?id=com.meisapps.pcbiounlock" target="_blank">
<img alt="Get it on Google Play" src="https://play.google.com/intl/en_us/badges/static/images/badges/en_badge_web_generic.png" height="80">
</a>

## Features
- Unlock your PC with your Android phone
- Connects via TCP or Bluetooth
- Windows / Linux / macOS* support

> [!WARNING]
> macOS support is considered experimental and not ready for end users.

Supports unlocking in the following applications:
### Windows
- Login/Unlock screen
- UAC prompt

### Linux
- sudo
- polkit
- GNOME, KDE, Cinnamon
- GDM, SDDM, LightDM
