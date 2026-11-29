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
    if (v === null) {
        return "none";
    }
    if (v instanceof Point) {
        return "at " + v.x + "/" + v.y;
    }
    return "named " + v + " (" + v.length + ")";
}

export function run(): void {
    let where: any = null;
    console.log(label(where));
    where = "home";
    console.log(label(where));
    where = new Point(4, 2);
    console.log(label(where));
    where.y = where.y * 10;
    console.log(label(where));
}
