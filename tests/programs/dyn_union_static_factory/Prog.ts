class Sq {
    side: number;

    constructor(side: number) {
        this.side = side;
    }

    area(): number {
        return this.side * this.side;
    }

    kind(): string {
        return "square";
    }
}

class Tri {
    w: number;
    height: number;

    constructor(w: number, height: number) {
        this.w = w;
        this.height = height;
    }

    area(): number {
        return this.w * this.height / 2;
    }

    kind(): string {
        return "triangle";
    }
}

class Shapes {
    static make(kind: string, n: number): any {
        if (kind === "sq") {
            return new Sq(n);
        }
        return new Tri(n, n * 2);
    }
}

export function run(): void {
    const a = Shapes.make("sq", 3);
    const b = Shapes.make("tri", 4);
    console.log(a.kind() + " " + a.area());
    console.log(b.kind() + " " + b.area());
    console.log(Shapes.make("sq", 2).area() + Shapes.make("tri", 2).area());
}
