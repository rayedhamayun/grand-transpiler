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

function measure(v: any): number {
    if (!(v instanceof Point)) {
        return v * 2;
    }
    return v.sum();
}

function label(v: any): string {
    return !(v instanceof Point) ? "plain " + (v + 1) : "point " + v.x;
}

export function run(): void {
    console.log(measure(5));
    console.log(measure(new Point(3, 4)));
    console.log(label(9));
    console.log(label(new Point(8, 0)));
}
