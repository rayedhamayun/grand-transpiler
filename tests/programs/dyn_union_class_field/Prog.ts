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

class Holder {
    item: any = "empty";

    describe(): string {
        if (this.item instanceof Point) {
            return "holds point " + this.item.sum();
        }
        return "holds " + this.item;
    }
}

export function run(): void {
    const h = new Holder();
    console.log(h.describe());
    h.item = new Point(5, 6);
    console.log(h.describe());
    h.item = "note";
    console.log(h.describe());
}
