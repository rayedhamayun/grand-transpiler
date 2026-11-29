class Animal {
    name: string;

    constructor(name: string) {
        this.name = name;
    }

    sound(): string {
        return "...";
    }

    describe(): string {
        return this.name + " says " + this.sound();
    }
}

class Dog extends Animal {
    constructor() {
        super("dog");
    }

    override sound(): string {
        return "woof";
    }

    fetch(): string {
        return "fetched";
    }
}

class Cat extends Animal {
    constructor() {
        super("cat");
    }

    override sound(): string {
        return "meow";
    }

    purr(): string {
        return "purr";
    }
}

export function introduce(animal: any): string {
    return "meet: " + animal.describe();
}

export function run(): void {
    console.log(new Cat().describe());
}
