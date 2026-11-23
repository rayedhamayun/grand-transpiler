abstract class Shape {
    static created = 0;
    protected label: string;

    constructor(label: string) {
        this.label = label;
        Shape.created++;
    }

    abstract area(): number;

    name(): string {
        return "shape";
    }

    describe(): string {
        return this.label + ": " + this.name() + " with area " + this.area();
    }
}

class Rect extends Shape {
    width: number;
    height: number;

    constructor(label: string, width: number, height: number) {
        super(label);
        this.width = width;
        this.height = height;
    }

    area(): number {
        return this.width * this.height;
    }

    override name(): string {
        return "rect " + this.width + "x" + this.height;
    }
}

class Square extends Rect {
    constructor(label: string, side: number) {
        super(label, side, side);
    }

    override name(): string {
        return "square, a kind of " + super.name();
    }

    side(): number {
        return this.width;
    }
}

class Blob extends Shape {
    constructor() {
        super("blob");
    }

    area(): number {
        return 7;
    }
}

class Node {
    shape: Shape;
    next: Node | null;

    constructor(shape: Shape, next: Node | null) {
        this.shape = shape;
        this.next = next;
    }
}

function totalArea(list: Node | null): number {
    let total = 0;
    for (let n = list; n !== null; n = n.next) {
        total += n.shape.area();
    }
    return total;
}

export function run(): void {
    const r = new Rect("r", 2, 5);
    const s = new Square("s", 3);
    const b: Shape = new Blob();
    const list = new Node(r, new Node(s, new Node(b, null)));
    for (let n: Node | null = list; n !== null; n = n.next) {
        console.log(n.shape.describe());
    }
    console.log(totalArea(list));
    console.log(Shape.created);

    let squares = 0;
    let sides = 0;
    for (let n: Node | null = list; n !== null; n = n.next) {
        if (n.shape instanceof Square) {
            squares++;
            sides += (n.shape as Square).side();
        }
    }
    console.log(squares + " " + sides);

    const bigger: Rect = r.area() > s.area() ? r : s;
    console.log(bigger.name());
    const same: Shape = s;
    console.log(same === s ? "same" : "different");
    console.log(b instanceof Rect ? "rect" : "not a rect");
}
