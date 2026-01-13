// Ink logic for capturing scribbles
// Using touch events for compatibility

let canvas, ctx;
let isDrawing = false;
let strokes = []; // Store strokes to send to server
let currentStroke = [];

function resizeCanvas() {
    const container = document.querySelector('.diff-container');
    if (canvas && container) {
        // We need to fit the canvas to the new content size
        // Note: Changing canvas size clears it.
        canvas.width = container.clientWidth;
        canvas.height = container.clientHeight; // This will now include the rendered diff content

        // Restore context settings
        ctx = canvas.getContext('2d');
        ctx.lineWidth = 3;
        ctx.lineCap = 'round';
        ctx.strokeStyle = 'black';
    }
}

function initCanvas() {
    canvas = document.getElementById('ink-canvas');
    if (!canvas) return;

    resizeCanvas();

    // Touch events
    canvas.addEventListener('touchstart', startDraw, { passive: false });
    canvas.addEventListener('touchmove', draw, { passive: false });
    canvas.addEventListener('touchend', endDraw);

    // Mouse events (for testing on desktop)
    canvas.addEventListener('mousedown', startDraw);
    canvas.addEventListener('mousemove', draw);
    canvas.addEventListener('mouseup', endDraw);
}

function getPos(e) {
    const rect = canvas.getBoundingClientRect();
    let x, y;
    if (e.touches && e.touches.length > 0) {
        x = e.touches[0].clientX - rect.left;
        y = e.touches[0].clientY - rect.top;
    } else {
        x = e.clientX - rect.left;
        y = e.clientY - rect.top;
    }
    return { x, y };
}

function startDraw(e) {
    e.preventDefault();
    isDrawing = true;
    const pos = getPos(e);
    currentStroke = [pos];
    ctx.beginPath();
    ctx.moveTo(pos.x, pos.y);
}

function draw(e) {
    if (!isDrawing) return;
    e.preventDefault();
    const pos = getPos(e);
    currentStroke.push(pos);
    ctx.lineTo(pos.x, pos.y);
    ctx.stroke();
}

function endDraw(e) {
    if (!isDrawing) return;
    isDrawing = false;
    strokes.push([...currentStroke]);
    console.log("Stroke saved", currentStroke.length);
}

function clearCanvas() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    strokes = [];
}

function saveComments(reviewId) {
    const data = JSON.stringify({ strokes: strokes, width: canvas.width, height: canvas.height });
    fetch(`/review/${reviewId}/comment`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: data
    })
        .then(res => res.json())
        .then(data => alert('Saved!'))
        .catch(err => alert('Error saving'));
}

window.onload = initCanvas;
