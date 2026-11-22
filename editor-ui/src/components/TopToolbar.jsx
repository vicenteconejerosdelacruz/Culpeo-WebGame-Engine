import { useEffect, useRef, useState } from "react";

const FILE_MENU_ITEMS = [
    { id: "new", label: "New" },
    { id: "open", label: "Open" },
    { id: "save", label: "Save" },
    { id: "save-as", label: "Save As" },
    { id: "save-templates", label: "Save Templates" },
    { id: "close", label: "Close" },
];

export function TopToolbar({
    playState,
    onPlay,
    onPause,
    onStop,
    onFileAction,
}) {
    const [menuOpen, setMenuOpen] = useState(false);
    const menuRef = useRef(null);

    const isPlaying = playState === "playing";
    const isActiveSession = playState === "playing" || playState === "paused";

    useEffect(() => {
        if (!menuOpen) return;

        const handleOutsideClick = (event) => {
            if (menuRef.current && !menuRef.current.contains(event.target)) {
                setMenuOpen(false);
            }
        };

        const handleEscape = (event) => {
            if (event.key === "Escape") {
                setMenuOpen(false);
            }
        };

        document.addEventListener("mousedown", handleOutsideClick);
        document.addEventListener("keydown", handleEscape);
        return () => {
            document.removeEventListener("mousedown", handleOutsideClick);
            document.removeEventListener("keydown", handleEscape);
        };
    }, [menuOpen]);

    const handlePlayPauseClick = () => {
        if (isPlaying) {
            onPause?.();
        } else {
            onPlay?.();
        }
    };

    const handleItemSelect = (actionId) => {
        setMenuOpen(false);
        onFileAction?.(actionId);
    };

    return (
        <header className="top-toolbar">
            <div className="toolbar-left" ref={menuRef}>
                <button
                    type="button"
                    className={`file-menu-trigger ${menuOpen ? "open" : ""}`}
                    aria-haspopup="menu"
                    aria-expanded={menuOpen}
                    onClick={() => setMenuOpen((prev) => !prev)}
                >
                    File ▾
                </button>

                {menuOpen && (
                    <div className="file-menu-dropdown" role="menu">
                        {FILE_MENU_ITEMS.map((item) => (
                            <button
                                key={item.id}
                                type="button"
                                role="menuitem"
                                className="file-menu-item"
                                onClick={() => handleItemSelect(item.id)}
                            >
                                {item.label}
                            </button>
                        ))}
                    </div>
                )}
            </div>

            <div className="toolbar-center">
                <button
                    type="button"
                    className={`transport-btn ${isPlaying ? "active" : ""}`}
                    aria-label={isPlaying ? "Pause" : "Play"}
                    title={isPlaying ? "Pause" : "Play"}
                    onClick={handlePlayPauseClick}
                >
                    {isPlaying ? (
                        <svg viewBox="0 0 16 16" width="14" height="14" aria-hidden="true">
                            <rect x="3" y="2.5" width="3.5" height="11" rx="0.8" fill="currentColor" />
                            <rect x="9.5" y="2.5" width="3.5" height="11" rx="0.8" fill="currentColor" />
                        </svg>
                    ) : (
                        <svg viewBox="0 0 16 16" width="14" height="14" aria-hidden="true">
                            <polygon points="4,2.5 13.5,8 4,13.5" fill="currentColor" />
                        </svg>
                    )}
                </button>

                <button
                    type="button"
                    className="transport-btn"
                    aria-label="Stop"
                    title="Stop"
                    disabled={!isActiveSession}
                    onClick={onStop}
                >
                    <svg viewBox="0 0 16 16" width="14" height="14" aria-hidden="true">
                        <rect x="3.5" y="3.5" width="9" height="9" rx="1" fill="currentColor" />
                    </svg>
                </button>
            </div>

            <div className="toolbar-right" aria-hidden="true" />
        </header>
    );
}