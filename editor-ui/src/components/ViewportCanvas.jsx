import { useEffect, useRef } from "react";
import { EngineBridge } from "../bridge/engineBridge";

export function ViewportCanvas() {
    const containerRef = useRef(null);
    const canvasRef = useRef(null);

    useEffect(() => {
        const container = containerRef.current;
        const canvas = canvasRef.current;
        if (!container || !canvas) return;

        window.Module = window.Module || {};
        window.Module.canvas = canvas;

        const updateSize = () => {
            const dpr = window.devicePixelRatio || 1;
            const displayWidth = Math.max(1, container.clientWidth);
            const displayHeight = Math.max(1, container.clientHeight);
            const targetWidth = Math.round(displayWidth * dpr);
            const targetHeight = Math.round(displayHeight * dpr);

            if (canvas.width !== targetWidth || canvas.height !== targetHeight) {
                canvas.width = targetWidth;
                canvas.height = targetHeight;
            }

            EngineBridge.notifyCanvasResized(canvas.width, canvas.height);
        };

        updateSize();

        const observer = new ResizeObserver(updateSize);
        observer.observe(container);
        window.addEventListener("resize", updateSize);

        return () => {
            observer.disconnect();
            window.removeEventListener("resize", updateSize);
        };
    }, []);

    return (
        <div ref={containerRef} className="viewport-container">
            <canvas
                id="canvas"
                tabIndex={0}
                ref={canvasRef}
                onMouseDown={(e) => e.currentTarget.focus({ preventScroll: true })}
                onContextMenu={(e) => e.preventDefault()}
            />
        </div>
    );
}