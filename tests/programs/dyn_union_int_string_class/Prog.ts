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

function describe(v: any): string {
    if (v instanceof Point) {
        return "point " + v.sum();
    } else if (typeof v === "number") {
        return "number " + (v * 2);
    } else {
        return "text " + v;
    }
}

export function run(): void {
    let slot: any = 4;
    console.log(describe(slot));
    slot = "hi";
    console.log(describe(slot));
    slot = new Point(2, 3);
    console.log(describe(slot));
}
