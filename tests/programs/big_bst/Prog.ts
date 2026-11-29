class TreeNode {
    key: number;
    count = 1;
    left: TreeNode | null = null;
    right: TreeNode | null = null;

    constructor(key: number) {
        this.key = key;
    }
}

class SearchTree {
    root: TreeNode | null = null;
    size = 0;

    insert(key: number): SearchTree {
        if (this.root === null) {
            this.root = new TreeNode(key);
            this.size++;
            return this;
        }
        let at = this.root;
        while (true) {
            if (key === at.key) {
                at.count++;
                return this;
            }
            if (key < at.key) {
                if (at.left === null) {
                    at.left = new TreeNode(key);
                    break;
                }
                at = at.left;
            } else {
                if (at.right === null) {
                    at.right = new TreeNode(key);
                    break;
                }
                at = at.right;
            }
        }
        this.size++;
        return this;
    }

    contains(key: number): boolean {
        let at = this.root;
        while (at !== null) {
            if (key === at.key) {
                return true;
            }
            at = key < at.key ? at.left : at.right;
        }
        return false;
    }

    height(n: TreeNode | null): number {
        if (n === null) {
            return 0;
        }
        const l = this.height(n.left);
        const r = this.height(n.right);
        return 1 + (l > r ? l : r);
    }

    inorder(n: TreeNode | null): string {
        if (n === null) {
            return "";
        }
        return this.inorder(n.left) + n.key + (n.count > 1 ? "x" + n.count : "") + " " + this.inorder(n.right);
    }

    rangeSum(n: TreeNode | null, lo: number, hi: number): number {
        if (n === null) {
            return 0;
        }
        let sum = 0;
        if (n.key > lo) {
            sum += this.rangeSum(n.left, lo, hi);
        }
        if (n.key >= lo && n.key <= hi) {
            sum += n.key * n.count;
        }
        if (n.key < hi) {
            sum += this.rangeSum(n.right, lo, hi);
        }
        return sum;
    }

    removeFrom(n: TreeNode | null, key: number): TreeNode | null {
        if (n === null) {
            return null;
        }
        if (key < n.key) {
            n.left = this.removeFrom(n.left, key);
            return n;
        }
        if (key > n.key) {
            n.right = this.removeFrom(n.right, key);
            return n;
        }
        if (n.left === null) {
            this.size--;
            return n.right;
        }
        if (n.right === null) {
            this.size--;
            return n.left;
        }
        let successor = n.right;
        while (successor.left !== null) {
            successor = successor.left;
        }
        n.key = successor.key;
        n.count = successor.count;
        n.right = this.removeFrom(n.right, successor.key);
        return n;
    }

    remove(key: number): void {
        this.root = this.removeFrom(this.root, key);
    }

    extremes(): string {
        if (this.root === null) {
            return "empty";
        }
        let lo = this.root;
        while (lo.left !== null) {
            lo = lo.left;
        }
        let hi = this.root;
        while (hi.right !== null) {
            hi = hi.right;
        }
        return lo.key + ".." + hi.key;
    }
}

function report(t: SearchTree): void {
    console.log(t.inorder(t.root) + "| size " + t.size + ", height " + t.height(t.root) + ", " + t.extremes());
}

export function run(): void {
    const t = new SearchTree();
    t.insert(50).insert(30).insert(70).insert(20).insert(40).insert(60).insert(80).insert(30).insert(65).insert(10);
    report(t);
    console.log((t.contains(65) ? "has 65" : "no 65") + ", " + (t.contains(66) ? "has 66" : "no 66"));
    console.log(t.rangeSum(t.root, 25, 65) + " " + t.rangeSum(t.root, 0, 1000));
    t.remove(30);
    report(t);
    t.remove(50);
    report(t);
    t.remove(10);
    t.remove(99);
    report(t);
    const empty = new SearchTree();
    report(empty);
}
