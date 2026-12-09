"""Entry point for the packaged app (PyInstaller builds BTL-Music.exe from this)."""
import sys
from btl_music.app import main
sys.exit(main())
