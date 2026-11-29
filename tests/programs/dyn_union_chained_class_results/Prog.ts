class Square {
    side: number;

    constructor(side: number) {
        this.side = side;
    }

    scale(k: number): Square {
        return new Square(this.side * k);
    }

    area(): number {
        return this.side * this.side;
    }
}

class Rect {
    w: number;
    h: number;

    constructor(w: number, h: number) {
        this.w = w;
        this.h = h;
    }

    scale(k: number): Rect {
        return new Rect(this.w * k, this.h * k);
    }

    area(): number {
        return this.w * this.h;
    }
}

function grown(shape: any): number {
    return shape.scale(2).area();
}

export function run(): void {
    let s: any = new Square(3);
    console.log(grown(s));
    s = new Rect(1, 2);
    console.log(grown(s));
    console.log(grown(new Square(1)) + grown(new Rect(2, 5)));
}
