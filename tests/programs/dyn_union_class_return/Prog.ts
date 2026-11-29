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

function make(kind: number): any {
    if (kind == 0) {
        return new Point(1, 2);
    }
    if (kind == 1) {
        return "label";
    }
    return kind * 100;
}

export function run(): void {
    for (let k = 0; k < 3; k++) {
        const made: any = make(k);
        if (made instanceof Point) {
            console.log("point at " + made.x + "," + made.y);
        } else if (typeof made === "string") {
            console.log("string " + made);
        } else {
            console.log("number " + (made + 1));
        }
    }
}
