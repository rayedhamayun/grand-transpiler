class Inner {
    int value = 1;
    String name = "in";
}

class Outer {
    Inner inner = new Inner();
    int count = 0;
}

public class Prog {
    public static void run() {
        Object o = new Outer();
        ((Outer) o).inner.value = 5;
        ((Outer) o).inner.value += 3;
        ((Outer) o).inner.name = ((Outer) o).inner.name + "ner";
        ((Outer) o).count = ((Outer) o).inner.value * 2;
        System.out.println(((Outer) o).inner.value);
        System.out.println(((Outer) o).inner.name);
        System.out.println(((Outer) o).count);
        Object other = ((Outer) o).inner;
        ((Inner) other).value = 100;
        System.out.println(((Outer) o).inner.value + ((Outer) o).count);
    }
}
