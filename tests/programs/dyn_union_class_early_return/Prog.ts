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

function size(v: any): number {
    if (v instanceof Point) {
        return v.sum();
    }
    if (typeof v === "string") {
        return 100;
    }
    return v * 2;
}

export function run(): void {
    console.log(size(new Point(2, 5)));
    console.log(size("abc"));
    console.log(size(21));
}
