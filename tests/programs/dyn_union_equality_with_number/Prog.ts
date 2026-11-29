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

function isThree(v: any): string {
    return v === 3 ? "three" : "not three";
}

export function run(): void {
    console.log(isThree(3));
    console.log(isThree(4));
    console.log(isThree(new Point(1, 2)));
    console.log(isThree("3"));
}
