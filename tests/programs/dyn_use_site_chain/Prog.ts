class Leaf {
    value: number = 42;
}

class Branch {
    leaf: Leaf = new Leaf();

    child(): Leaf {
        return this.leaf;
    }
}

class Root {
    branch: Branch = new Branch();

    child(): Branch {
        return this.branch;
    }
}

export function read(root: any): number {
    return root.child().child().value;
}

export function run(): void {
    console.log(new Root().child().child().value);
}
