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

function make(i: number): any {
    if (i % 3 == 0) {
        return new Circle(i + 1);
    }
    if (i % 3 == 1) {
        return new Square(i);
    }
    return new Triangle(i, 4);
}

export function run(): void {
    for (let i = 0; i < 6; i++) {
        const shape: any = make(i);
        console.log(shape.name() + " " + shape.area());
    }
}
