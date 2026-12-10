# HD text fonts

The OpenGL renderer draws text with two font files, read as game files:

    data\global\fonts\formal436.ttf   body text
    data\global\fonts\exocet.ttf      titles and buttons

They are not in the repository. Both are commercial fonts (Exocet is Emigre's, Formal436 BT is Bitstream's) and their licences do not allow redistribution. Put your own copies in this folder; the build copies any *.ttf/*.otf here to data\global\fonts beside d2.exe, and git ignores them. Without them that text uses the original bitmap fonts.

Other fonts can be used with -hdfont and -hdtitlefont (docs/config.md).
