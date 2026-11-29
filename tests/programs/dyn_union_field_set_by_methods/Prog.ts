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

class Cell {
    value: any = 0;

    setText(t: string): void {
        this.value = t;
    }

    setNumber(n: number): void {
        this.value = n;
    }

    setPoint(x: number, y: number): void {
        this.value = new Point(x, y);
    }

    show(): string {
        if (typeof this.value === "number") {
            return "number " + (this.value + 1);
        }
        if (this.value instanceof Point) {
            return "point " + this.value.sum();
        }
        return "text " + this.value;
    }
}

export function run(): void {
    const c = new Cell();
    console.log(c.show());
    c.setText("abc");
    console.log(c.show());
    c.setNumber(41);
    console.log(c.show());
    c.setPoint(2, 5);
    console.log(c.show());
}
