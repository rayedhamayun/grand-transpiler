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

function depth(t: any): number {
    if (t === null) {
        return 0;
    }
    const l = depth(t.left);
    const r = depth(t.right);
    return 1 + (l > r ? l : r);
}

function sum(t: any): number {
    return t === null ? 0 : t.value + sum(t.left) + sum(t.right);
}

function leaves(t: any): number {
    if (t === null) {
        return 0;
    }
    if (t.left === null && t.right === null) {
        return 1;
    }
    return leaves(t.left) + leaves(t.right);
}

export function run(): void {
    const t = new Tree(1, new Tree(2, new Tree(4, null, null), null), new Tree(3, new Tree(5, null, new Tree(6, null, null)), new Tree(7, null, null)));
    console.log(depth(t) + " " + sum(t) + " " + leaves(t));
    console.log(depth(t.right) + " " + sum(t.left) + " " + leaves(null));
}
