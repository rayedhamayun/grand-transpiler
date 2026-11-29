class Point {
    x: number;
    y: number;

    constructor(x: number, y: number) {
        this.x = x;
        this.y = y;
    }

    sum(): number {
        return this.x + this.y;
    }
}

let state: any = 0;

function step(): void {
    if (typeof state === "number") {
        state = state < 2 ? state + 1 : "done";
    } else if (state instanceof Point) {
        state.x = state.x + 1;
    } else if (state === "done") {
        state = new Point(1, 1);
    }
}

function show(): string {
    if (typeof state === "number") {
        return "count " + state;
    }
    if (typeof state === "string") {
        return "word " + state;
    }
    return "point " + state.sum();
}

export function run(): void {
    for (let i = 0; i < 6; i++) {
        step();
        console.log(show());
    }
}
