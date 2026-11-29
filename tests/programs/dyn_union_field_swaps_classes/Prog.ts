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

class Circle {
    r: number;

    constructor(r: number) {
        this.r = r;
    }

    area(): number {
        return 3 * this.r * this.r;
    }
}

class Holder {
    item: any;

    constructor(item: any) {
        this.item = item;
    }

    measure(): string {
        if (this.item instanceof Circle) {
            return "circle " + this.item.area();
        }
        return "point " + this.item.sum();
    }
}

export function run(): void {
    const h = new Holder(new Point(1, 2));
    console.log(h.measure());
    h.item = new Circle(2);
    console.log(h.measure());
    h.item.r = 3;
    console.log(h.measure());
    h.item = new Point(10, 10);
    console.log(h.measure());
}
