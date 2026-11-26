class Shape {
    name: string;
    sides: number;

    constructor(name: string, sides: number) {
        this.name = name;
        this.sides = sides;
    }

    describe(): string {
        return this.name + " with " + this.sides + " sides";
    }
}

let total: any = 0;

function add(amount: any): void {
    total += amount;
}

function scale(value: any, factor: any): any {
    return value * factor;
}

function greet(who: any): any {
    return "hello " + who;
}

export function run(): void {
    let count: any = 3;
    count = count + 4;
    console.log(count);
    console.log(scale(count, 2));
    console.log(greet("grand"));

    for (let i: any = 0; i < 3; i++) {
        add(i * 10);
    }
    console.log("total " + total);

    const shape: any = new Shape("triangle", 3);
    console.log(shape.describe());
    shape.sides = shape.sides + 1;
    console.log(shape.sides);
    console.log(shape.name + "!");

    let word: any = "abc";
    word = word + count;
    console.log(word);
    if (count > 5 && word !== "abc") {
        console.log("both changed");
    }
    const n: number = count;
    console.log(n - 1);
}
