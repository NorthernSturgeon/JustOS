#include "kaslr.h"

static uint64_t splitmix64(uint64_t n) {
    n += 0x9e3779b97f4a7c15;
    n = (n ^ (n >> 30)) * 0xbf58476d1ce4e5b9;
    n = (n ^ (n >> 27)) * 0x94d049bb133111eb;
    return n ^ (n >> 31);
}

KASLREdges edges;

void kaslr_init(){
	edges.capacity = 4;
	edges.edges_list = AllocateZeroPool(edges.capacity*sizeof(uint64_t));
	if (!edges.edges_list) Fatality(6, 11223301);
	edges.entries = 0;
}

void kaslr_add(uint64_t address){
	if (edges.entries*100 / edges.capacity > 50){
		uint64_t *new_table = AllocateZeroPool(2*edges.capacity*sizeof(uint64_t));
		if (!new_table) Fatality(6, 11223302);

		size_t new_cap = edges.capacity*2;

		for (size_t i = 0; i < edges.capacity; i++){
			if (edges.edges_list[i]){
				uint64_t h = splitmix64(edges.edges_list[i]) % new_cap;
				while (new_table[h]) h = (h + 1) % new_cap;

				new_table[h] = edges.edges_list[i];
			}
		}

		FreePool(edges.edges_list);

		edges.edges_list = new_table;
		edges.capacity = new_cap;
	}

	uint64_t hash = splitmix64(address) % edges.capacity;
	while (edges.edges_list[hash]) {
		if (edges.edges_list[hash] == address) return;
		hash = (hash + 1) % edges.capacity;
	}

	edges.edges_list[hash] = address;
	edges.entries++;
}

static KASLREntry *p2v;
static KASLREntry *v2p;
static uint64_t size;

static void siftdown(KASLREntry *array, size_t i, size_t heapsize){
	KASLREntry current = array[i];
	size_t child;

	while((child = 2*i + 1) < heapsize){
		if (child + 1 < heapsize && array[child+1].key > array[child].key) child++;
		if (!(array[child].key > current.key)) break;

		array[i] = array[child];
		i = child;
	}
	array[i] = current;
}

static void heapsort(KASLREntry *array){
	for(size_t i = size/2; i > 0;){
		siftdown(array, --i, size);
	}

	for (size_t i = 1; i < size; i++){
		KASLREntry temp = array[0];
		array[0] = array[size-i];
		array[size-i] = temp;
		siftdown(array, 0, size-i);
	}
}

static uint64_t kaslr_binsearch(KASLREntry *array, uint64_t start){
	int64_t l = -1, r = (int64_t)size;

	while (r - l > 1){
		int64_t m = (r + l) / 2;
		if (array[m].key <= start) l = m;
		else r = m;
	}

	return (uint64_t)r;
}

VOID* phys_to_virt(UINT64 p){
	if ((INT64)p < 0) return (void*)p;
	size_t idx = kaslr_binsearch(p2v, p)-1;
	return (void*)(p2v[idx].value + (p - p2v[idx].key));
}

VOID* virt_to_phys(UINT64 p){
	if ((INT64)p >= 0) return (void*)p;
	size_t idx = kaslr_binsearch(v2p, p)-1;
	return (void*)(v2p[idx].value + (p - v2p[idx].key));
}

UINT64 kaslr_finalize(boot_info_t *btinfo, KASLREntry *stack, UINT64 max_address){
	size = 1 + edges.entries;
	v2p = stack - size;
	p2v = v2p - size;

	p2v[0].key = 0ull;
	for (size_t i = 1, j = 0; i < size; i++, j++){
		while (!edges.edges_list[j]) j++;
		p2v[i].key = edges.edges_list[j];

		edges.edges_list[j] = 0;
	}

	heapsort(p2v);

	EFI_RNG_PROTOCOL *rng;
	EFI_GUID rng_guid = EFI_RNG_PROTOCOL_GUID;
	EFI_STATUS status = LibLocateProtocol(&rng_guid, (VOID**)&rng);
	if (EFI_ERROR(status)){
		Fatality(1234, status);
	}

	status = uefi_call_wrapper(rng->GetRNG, 4, rng, NULL, size*sizeof(KASLREntry), v2p);
	if (EFI_ERROR(status)){
		Fatality(4321, status);
	}

	// fisher-yates
	for (size_t i = 0; i < size; i++){
		size_t j = v2p[i].key % (i + 1);
		edges.edges_list[i] = edges.edges_list[j];
		edges.edges_list[j] = i;
	}

	// randomize
	size_t budget = MAX_PHY_ADDR - max_address;
	uint64_t virt_start = 0xffff800000000000ull;

	for (size_t j = 0; j < size; j++) {
		size_t i = edges.edges_list[j];
		edges.edges_list[j] = 0;

		size_t max_gap = budget / (size - j);
		size_t r_i = (v2p[i].value % (max_gap + 1)) & ~0xFFFull;

		p2v[i].value = virt_start + r_i;
		virt_start = p2v[i].value + ((i == size - 1 ? max_address : p2v[i+1].key) - p2v[i].key);
		budget -= r_i;

		p2v[i].value = virt_start | p2v[i].key;
		v2p[i].key = p2v[i].value;
		v2p[i].value = p2v[i].key;
	}
	heapsort(v2p);

	FreePool(edges.edges_list);

	btinfo->kaslr_len = size;
	btinfo->kaslr_p2v = phys_to_virt((UINT64)p2v);
	btinfo->kaslr_v2p = phys_to_virt((UINT64)v2p);

	return (UINT64)p2v;
}