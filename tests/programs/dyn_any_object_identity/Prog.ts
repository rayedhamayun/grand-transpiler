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
    const a: any = new Point(1, 2);
    const b: any = a;
    const c: any = new Point(1, 2);
    console.log(same(a, b));
    console.log(same(a, c));
    b.x = 10;
    console.log(a.x + " " + c.x);
    console.log(a !== c ? "not c" : "c");
}
