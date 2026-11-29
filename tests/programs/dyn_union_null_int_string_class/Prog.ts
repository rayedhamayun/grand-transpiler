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
    if (v === null) {
        return "nothing";
    }
    if (typeof v === "number") {
        return "number " + (v - 1);
    }
    if (v instanceof Point) {
        return "point at " + v.x + "," + v.y;
    }
    return "text " + v;
}

export function run(): void {
    let slot: any = null;
    console.log(describe(slot));
    slot = 10;
    console.log(describe(slot));
    slot = new Point(3, 4);
    console.log(describe(slot));
    slot = "end";
    console.log(describe(slot));
    slot = null;
    console.log(describe(slot) + "!");
}
