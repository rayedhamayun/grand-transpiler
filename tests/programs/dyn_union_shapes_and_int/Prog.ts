class Circle {
    r: number;

    constructor(r: number) {
        this.r = r;
    }

    area(): number {
        return 3 * this.r * this.r;
    }

    name(): string {
        return "circle";
    }
}

class Square {
    side: number;

    constructor(side: number) {
        this.side = side;
    }

    area(): number {
        return this.side * this.side;
    }

    name(): string {
        return "square";
    }
}

class Triangle {
    base: number;
    height: number;

    constructor(base: number, height: number) {
        this.base = base;
        this.height = height;
    }

    area(): number {
        return Math.trunc(this.base * this.height / 2);
    }

    name(): string {
        return "triangle";
    }
}

function area(v: any): number {
    if (v instanceof Circle) {
        return v.area();
    }
    if (v instanceof Square) {
        return v.area() + 1;
    }
    return v * v;
}

export function run(): void {
    console.log(area(new Circle(2)));
    console.log(area(new Square(3)));
    console.log(area(5));
}
