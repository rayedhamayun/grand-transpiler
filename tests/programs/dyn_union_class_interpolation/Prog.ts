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

function label(v: any): string {
    if (v instanceof Point) {
        return `(${v.x}, ${v.y})`;
    }
    return `[${v}]`;
}

export function run(): void {
    console.log(label(new Point(3, 4)));
    console.log(label(8));
    console.log(label("eight"));
}
