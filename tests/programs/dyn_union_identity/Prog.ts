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

function same(a: any, b: any): string {
    return a === b ? "same" : "different";
}

export function run(): void {
    const p = new Point(1, 1);
    const q = new Point(1, 1);
    console.log(same(p, p));
    console.log(same(p, q));
    console.log(same(p, 3));
    console.log(same(3, 3));
}
