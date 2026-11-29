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

function show(v: any): string {
    if (v === null) {
        return "nothing";
    }
    if (v instanceof Point) {
        return "point " + v.sum();
    }
    return "number " + (v - 1);
}

export function run(): void {
    let slot: any = null;
    console.log(show(slot));
    slot = 10;
    console.log(show(slot));
    slot = new Point(3, 3);
    console.log(show(slot));
    slot = null;
    console.log(show(slot));
}
