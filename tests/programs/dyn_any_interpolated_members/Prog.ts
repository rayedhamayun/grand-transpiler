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

export function run(): void {
    const p: any = new Point(3, 9);
    let label: any = "pt";
    console.log(`${label}(${p.x}, ${p.y}) sums to ${p.sum()}`);
    p.x = p.x * 2;
    label = label + "2";
    console.log(`${label}: ${p.x + p.y} and ${p.sum() > 20 ? "big" : "small"}`);
}
