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

class Wrapper {
    value: any;

    constructor(value: any) {
        this.value = value;
    }

    weight(): number {
        if (this.value instanceof Point) {
            return this.value.sum();
        }
        return this.value;
    }
}

export function run(): void {
    console.log(new Wrapper(new Point(6, 7)).weight());
    console.log(new Wrapper(40).weight());
}
