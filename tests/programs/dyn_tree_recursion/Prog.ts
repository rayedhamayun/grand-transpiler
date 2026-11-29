class Tree {
    value: number;
    left: any;
    right: any;

    constructor(value: number, left: any, right: any) {
        this.value = value;
        this.left = left;
        this.right = right;
    }
}

function sum(t: any): number {
    if (t === null) {
        return 0;
    }
    return t.value + sum(t.left) + sum(t.right);
}

function depth(t: any): number {
    if (t === null) {
        return 0;
    }
    const l = depth(t.left);
    const r = depth(t.right);
    return 1 + (l > r ? l : r);
}

export function run(): void {
    const tree = new Tree(1, new Tree(2, new Tree(4, null, null), null), new Tree(3, null, null));
    console.log(sum(tree));
    console.log(depth(tree));
}
