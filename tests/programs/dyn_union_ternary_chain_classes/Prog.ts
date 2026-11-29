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

function describe(v: any): string {
    return v instanceof Circle ? "circle r=" + v.r
        : v instanceof Square ? "square s=" + v.side
        : "number " + v;
}

export function run(): void {
    console.log(describe(new Circle(4)));
    console.log(describe(new Square(9)));
    console.log(describe(12));
}
