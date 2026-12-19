<p align="center">
  <img src="icons/172x172/al-jazeera-x.png" alt="Al Jazeera X app icon" width="96">
</p>

# Al Jazeera X

Read Al Jazeera headlines on Sailfish OS. The native app uses C++, Qt Network, QML, and Sailfish Silica. It connects to Al Jazeera’s public RSS feed directly.

## News preview

- Browse the latest stories and filter them by topic.
- Search loaded headlines and summaries, and bookmark stories on the device.
- Adjust the reading text size and open full articles on Al Jazeera’s website.
- Pull down to refresh. Previously loaded stories remain available when the feed can’t be reached.

The Breaking tab displays stories explicitly marked as breaking in the feed. Thumbnails appear when the publisher includes them. The news preview has run on the **Sailfish OS 5.1.0.11 i486 emulator**.

## Install a preview build

Download the RPM for your architecture from [GitHub Releases](https://github.com/PreMoCon2/al-jazeera-x/releases). On a Sailfish phone, open the downloaded package to install it. Each release lists the target OS and which packages have been tested.

## Build and run

1. Install the [Sailfish SDK](https://docs.sailfishos.org/Tools/Sailfish_SDK/) with its emulator and i486 target.
2. Open `al-jazeera-x.pro` in Sailfish IDE from a project path without spaces.
3. Select the matching i486 kit and press **Ctrl+R** to build, deploy, and launch the app.

With the matching target installed, you can also package the project from the SDK command line:

```sh
sfdk -c target=SailfishOS-5.1.0.11-i486 build
```

## Branding and content

The [branding folder](branding/) includes the app’s logo, a scalable source file, and light and dark wallpapers. The Arabic artwork reads **نبأ** and uses [Aref Ruqaa](https://github.com/aliftype/aref-ruqaa).

Al Jazeera X is an independent project. Headlines and summaries come from the [public Al Jazeera RSS feed](https://www.aljazeera.com/xml/rss/all.xml). Al Jazeera retains its rights in the source content and trademarks.

The source rights are reserved. The [license](LICENSE) permits downloading, installing, and running the RPMs published by this project.
