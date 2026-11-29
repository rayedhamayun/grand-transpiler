class Shape {
    label(): any {
        return 0;
    }
}

class Square extends Shape {
    side: number;

    constructor(side: number) {
        super();
        this.side = side;
    }

    label(): any {
        return "square " + this.side;
    }
}

class Dot extends Shape {
    label(): any {
        return 99;
    }
}

function show(s: Shape): string {
    const l = s.label();
    if (typeof l === "number") {
        return "#" + (l + 1);
    }
    return "name " + l;
}

export function run(): void {
    console.log(show(new Shape()));
    console.log(show(new Square(4)));
    console.log(show(new Dot()));
}
