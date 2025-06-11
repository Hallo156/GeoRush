package Lists;

import java.util.ArrayList;

public abstract class ListO<T> {

    private ArrayList<T> list;

    public ListO() {
        list = new ArrayList<>();
    }

    public void addItem(T item) {
        list.add(item);
    }

    public void removeItem(T item) {
        list.remove(item);
    }

}
