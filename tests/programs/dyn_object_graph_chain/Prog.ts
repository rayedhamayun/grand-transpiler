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

export function run(): void {
    const root: any = new Root();
    console.log(root.child().child().value);
    const branch: any = root.child();
    branch.leaf.value = 7;
    console.log(root.branch.leaf.value);
}
