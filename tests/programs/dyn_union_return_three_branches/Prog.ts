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

function pick(k: number): any {
    if (k === 0) {
        return 7;
    }
    if (k === 1) {
        return "seven";
    }
    return new Point(k, 4);
}

function describe(v: any): string {
    if (typeof v === "number") {
        return "int " + (v * 3);
    }
    if (typeof v === "string") {
        return "str " + v + "!";
    }
    return "point " + v.sum();
}

export function run(): void {
    for (let k = 0; k < 4; k++) {
        console.log(describe(pick(k)));
    }
}
