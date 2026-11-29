class Box {
    value: number;

    constructor(value: number) {
        this.value = value;
    }
}

class Pair {
    left: Box;
    right: Box;

    constructor(left: Box, right: Box) {
        this.left = left;
        this.right = right;
    }

    swap(): void {
        const t = this.left;
        this.left = this.right;
        this.right = t;
    }
}

export function run(): void {
    const shared = new Box(1);
    const p = new Pair(shared, shared);
    const q = new Pair(shared, new Box(1));
    p.left.value = 5;
    console.log(p.right.value + " " + q.left.value + " " + q.right.value);
    console.log((p.left === p.right ? "same" : "diff") + " " + (q.left === q.right ? "same" : "diff"));
    q.swap();
    q.left.value = 9;
    console.log(shared.value + " " + q.right.value + " " + (q.right === shared ? "shared" : "other"));
    let walker = q.left;
    walker = q.right;
    walker.value += 100;
    console.log(p.left.value + " " + q.left.value);
}
