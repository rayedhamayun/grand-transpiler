abstract class Shape {
    abstract area(): number;

    report(): string {
        return "area " + this.area();
    }
}

class Rect extends Shape {
    w: number;
    h: number;

    constructor(w: number, h: number) {
        super();
        this.w = w;
        this.h = h;
    }

    override area(): number {
        return this.w * this.h;
    }
}

class Dot extends Shape {
    constructor() {
        super();
    }

    override area(): number {
        return 0;
    }
}

function create(kind: string): any {
    if (kind == "rect") {
        return new Rect(3, 4);
    }
    return new Dot();
}

export function run(): void {
    const a: any = create("rect");
    const b: any = create("dot");
    console.log(a.report());
    console.log(b.report());
    console.log(a.area() + b.area());
}
