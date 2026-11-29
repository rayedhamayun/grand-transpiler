abstract class Animal {
    name: string;

    constructor(name: string) {
        this.name = name;
    }

    abstract sound(): string;

    describe(): string {
        return this.name + " says " + this.sound();
    }
}

class Dog extends Animal {
    constructor(name: string) {
        super(name);
    }

    sound(): string {
        return "woof";
    }

    fetch(): string {
        return this.name + " fetches";
    }
}

class Cat extends Animal {
    lives = 9;

    constructor(name: string) {
        super(name);
    }

    sound(): string {
        return "meow";
    }
}

function intro(a: any): string {
    let line = a.describe() + " (" + a.name.length + " letters)";
    if (a instanceof Dog) {
        line = line + ", " + a.fetch();
    }
    if (a instanceof Cat) {
        line = line + ", " + a.lives + " lives";
    }
    return line;
}

export function run(): void {
    console.log(intro(new Dog("rex")));
    console.log(intro(new Cat("whiskers")));
    let pet: any = new Dog("fido");
    pet.name = pet.name + "!";
    console.log(intro(pet));
}
