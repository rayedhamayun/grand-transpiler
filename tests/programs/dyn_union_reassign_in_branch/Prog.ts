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

function process(v: any): string {
    if (v instanceof Point) {
        const total = v.sum();
        v = "was point";
        return v + " " + total;
    }
    return "kept " + v;
}

export function run(): void {
    console.log(process(new Point(2, 8)));
    console.log(process(4));
}
