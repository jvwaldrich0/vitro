# SPDX-License-Identifier: GPL-3.0-or-later
"""Which Material Symbol draws each icon.

SAME: one name per picture of the base theme; every other name of that picture follows it.
OWN: names that get their own picture, because the base has none or shares one that misleads.
"""
SAME = {
    'ok': 'check', 'add': 'add', 'cpu': 'memory', 'ram': 'memory-alt', 'tag': 'sell', 'find': 'search', 'hint': 'visibility-off', 'link': 'link',
    'lock': 'lock', 'plug': 'power', 'alarm': 'timer', 'clock': 'schedule', 'go-up': 'arrow-upward', 'group': 'group', 'phone': 'smartphone',
    'delete': 'delete', 'expand': 'keyboard-arrow-down', 'go-out': 'logout', 'gohome': 'home', 'pan-up': 'keyboard-arrow-up', 'rating': 'star',
    'reload': 'sync', 'remove': 'remove', 'unlock': 'lock-open', 'upload': 'upload', 'window': 'web-asset', 'go-down': 'arrow-downward',
    'go-jump': 'open-in-new', 'go-next': 'arrow-forward', 'im-user': 'person', 'klipper': 'content-paste', 'mic-off': 'mic-off',
    'pan-end': 'keyboard-arrow-right', 'send-to': 'send', 'zoom-in': 'zoom-in', 'darkmode': 'dark-mode', 'download': 'download', 'edit-cut': 'content-cut',
    'zoom-out': 'zoom-out', 'bluetooth': 'bluetooth', 'bookmarks': 'bookmark', 'configure': 'settings', 'dialog-no': 'close', 'edit-copy': 'content-copy',
    'edit-redo': 'redo', 'edit-undo': 'undo', 'mail-read': 'mail', 'mic-ready': 'mic', 'open-menu': 'menu', 'pan-start': 'keyboard-arrow-left',
    'sort-name': 'swap-vert', 'view-grid': 'grid-view', 'view-list': 'view-list', 'view-more': 'more-horiz', 'arrow-left': 'arrow-back',
    'audio-card': 'volume-up', 'brightness': 'light-mode', 'data-error': 'error', 'edit-reset': 'rotate-left', 'entry-edit': 'edit',
    'folder-new': 'create-new-folder', 'help-about': 'info', 'media-play': 'play-arrow', 'media-stop': 'stop', 'progress-0': 'progress-activity',
    'view-reset': 'restart-alt', 'visibility': 'visibility', 'zoom-share': 'cast', 'media-eject': 'eject', 'media-pause': 'pause', 'print-error': 'print',
    'view-filter': 'filter-alt', 'view-photos': 'photo-camera', 'adjustlevels': 'tune', 'data-warning': 'warning', 'document-new': 'note-add',
    'folder-cloud': 'cloud', 'folder-image': 'image', 'folder-music': 'music-note', 'folder-video': 'movie', 'media-paused': 'pause',
    'media-record': 'fiber-manual-record', 'notification': 'notifications', 'security-low': 'shield', 'sidebar-show': 'left-panel-open',
    'user-desktop': 'desktop-windows', 'view-history': 'history', 'view-restore': 'close-fullscreen', 'audio-headset': 'headphones',
    'bluetooth-off': 'bluetooth-disabled', 'document-save': 'save', 'drive-network': 'dns', 'drive-optical': 'album', 'folder-import': 'file-open',
    'folder-remote': 'public', 'media-playing': 'play-arrow', 'media-shuffle': 'shuffle', 'password-copy': 'key', 'view-calendar': 'calendar-month',
    'zoom-fit-best': 'open-in-full', 'dialog-scripts': 'code', 'drive-harddisk': 'hard-drive', 'input-touchpad': 'mouse', 'view-dashboard': 'dashboard',
    'view-right-new': 'splitscreen-right', 'dialog-question': 'help', 'folder-download': 'download', 'keyboard-layout': 'keyboard',
    'media-removable': 'usb', 'system-shutdown': 'power-settings-new', 'audio-volume-low': 'volume-mute', 'audio-volume-off': 'volume-off',
    'folder-documents': 'description', 'media-repeat-all': 'repeat', 'media-seek-forward': 'skip-next', 'view-more-vertical': 'more-vert',
    'audio-volume-medium': 'volume-down', 'media-seek-backward': 'skip-previous', 'view-media-playlist': 'queue-music',
    'notification-disabled': 'notifications-off', 'view-split-top-bottom': 'splitscreen-bottom', 'text-x-script-terminal': 'terminal',
}

OWN = {
    'places': {
        'network-server': 'dns', 'folder-templates': 'note-add', 'folder-games': 'sports-esports', 'folder-development': 'code', 'folder-projects': 'code',
        'folder-publicshare': 'group', 'folder-recent': 'history', 'folder-favorites': 'star', 'folder-favorite': 'star',
    },
    'devices': {
        'computer': 'desktop-windows', 'computer-laptop': 'laptop-mac', 'camera-photo': 'photo-camera', 'camera-web': 'videocam',
        'input-keyboard': 'keyboard', 'video-card': 'developer-board', 'network-wired': 'lan', 'audio-headphones': 'headphones', 'dialog-memory': 'memory-alt',
    },
    'actions': {
        'color-picker': 'colorize', 'document-open': 'folder-open', 'external-link': 'open-in-new', 'globe': 'public', 'pin': 'push-pin', 'window-pin': 'push-pin',
        'help-hint': 'lightbulb', 'insert-text': 'text-fields', 'view-media-lyrics': 'lyrics', 'media-repeat-single': 'repeat-one',
        'media-playlist-repeat-song': 'repeat-one', 'system-switch-user': 'switch-account', 'system-suspend': 'bedtime', 'system-suspend-hibernate': 'mode-standby',
        'system-reboot': 'restart-alt', 'application-exit': 'logout', 'edit-clear': 'backspace', 'list-remove': 'remove', 'view-list-details': 'view-list',
        'view-list-tree': 'account-tree', 'view-list-icons': 'grid-view', 'object-rotate-right': 'rotate-right', 'edit-delete-remove': 'delete-forever',
        'bookmark-new': 'bookmark-add', 'contact-new': 'person-add', 'window-new': 'open-in-new', 'tab-new': 'tab-new-right', 'document-share': 'share',
        'input-num-on': 'dialpad', 'folder-open': 'folder-open',
    },
    'status': {
        'dialog-ok-apply': 'check', 'dialog-password': 'password', 'mail-unread': 'mark-email-unread', 'dialog-information': 'info',
        'network-vpn': 'vpn-key', 'network-connect': 'link', 'network-offline': 'wifi-off', 'network-wireless-disconnected': 'signal-wifi-off',
        'temperature-warm': 'device-thermostat', 'utilities-system-monitor': 'monitoring', 'system-software-update': 'system-update-alt', 'update-none': 'check-circle',
        'system-suspend-inhibited': 'coffee', 'preferences-desktop-screensaver': 'bedtime', 'power-profile-performance': 'bolt', 'power-profile-power-saver': 'eco',
        'weather-few-clouds': 'partly-cloudy-day', 'weather-clouds': 'cloud', 'weather-overcast': 'cloud', 'weather-fog': 'foggy', 'weather-none-available': 'cloud-off',
        'weather-showers': 'rainy', 'weather-showers-scattered': 'rainy', 'weather-snow': 'weather-snowy', 'weather-storm': 'thunderstorm',
        'weather-clear-night': 'bedtime',
    },
}
# these also exist as colorful pictures: only the one-color variant changes
SYMBOLIC_ONLY = {'computer', 'computer-laptop', 'video-card', 'utilities-system-monitor', 'system-software-update', 'preferences-desktop-screensaver', 'dialog-memory', 'input-keyboard'}
